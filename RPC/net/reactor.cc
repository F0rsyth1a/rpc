#include<sys/socket.h>
#include<sys/epoll.h>
#include<sys/eventfd.h>
#include<assert.h>
#include<string.h>
#include<algorithm>

#include"../comm/log.h"
#include"../comm/mutex.h"
#include"../coroutine/coroutine.h"
#include"../coroutine/coroutine_hook.h"
#include"reactor.h"
#include"fd_event.h"
#include"timer.h"

extern read_func_ptr_t g_sys_read_func;
extern write_func_ptr_t g_sys_write_func;

namespace tinyrpc
{

static thread_local Reactor *reactor_ptr_tl_ = nullptr;
static thread_local int max_epoll_timeout_tl_ = 10000;
static CoroutineTaskQue *cor_task_que_tl_;

Reactor::Reactor()
{
    if(reactor_ptr_tl_ != nullptr){
        ERROR_LOG << "this thread has already exist a reactor";
        Exit(0);
    }

    tid_ = get_tid();
    DEBUG_LOG << "thread[" << tid_ << "] create a reactor";
    reactor_ptr_tl_ = this;

    if((epollfd_ = epoll_create(1)) <= 0){
        ERROR_LOG << "start server error. sys err = " << strerror(errno);
        Exit(0);
    }
    else{
        DEBUG_LOG << "epollfd = " << epollfd_;
    }

    if((weak_fd_ = eventfd(0, EFD_NONBLOCK)) <= 0){
        ERROR_LOG << "start server error. sys err = " << strerror(errno);
        Exit(0);
    }
    DEBUG_LOG << "weakfd = " << weak_fd_;
    add_weakup_fd();
}

Reactor::~Reactor()
{
    DEBUG_LOG << "~Reactor";
    close(epollfd_);
    if(timer_ != nullptr){
        delete timer_;
        timer_ = nullptr;
    }
    reactor_ptr_tl_ = nullptr;
}

Reactor *Reactor::get_reactor()
{
    if(reactor_ptr_tl_ == nullptr){
        DEBUG_LOG << "create new Reactor";
        reactor_ptr_tl_ = new Reactor();
    }
    return reactor_ptr_tl_;
}

void Reactor::add_event(int fd, epoll_event ev, bool isweakup)
{
    if(fd == -1){
        ERROR_LOG << "add error. fd == -1";
        return ;
    }
    if(is_loop_thread()){
        add_event_in_loop_thread(fd, ev);
        return ;
    }
    {
        Mutex::Lock lock(mtx_);
        pending_add_fds_.insert({fd, ev});
    }
    if(isweakup){
        weakup();
    }
}

void Reactor::del_event(int fd, bool isweakup)
{
    if(fd == -1){
        ERROR_LOG << "add error. fd == -1";
        return ;
    }
    if(is_loop_thread()){
        del_event_in_loop_thread(fd);
        return ;
    }
    {
        Mutex::Lock lock(mtx_);
        pending_del_fds_.push_back(fd);
    }
    if(isweakup){
        weakup();
    }
}

void Reactor::weakup()
{
    if(!is_looping_){
        return ;
    }
    uint64_t tmp = 1;
    if(g_sys_write_func(weak_fd_, &tmp, 8) != 8){
        ERROR_LOG << "write weakupfd[" << weak_fd_ << "] error";
    }
}

bool Reactor::is_loop_thread() const
{
    if(tid_ == get_tid_t()){
        return true;
    }
    return false;
}

void Reactor::add_weakup_fd()
{
    int flag = EPOLL_CTL_ADD;
    epoll_event ev;
    ev.data.fd = weak_fd_;
    ev.events = EPOLLIN;
    if((epoll_ctl(epollfd_, flag, weak_fd_, &ev)) != 0){
        ERROR_LOG << "epoll_ctl error, fd[" << weak_fd_ << "], err = " << strerror(errno);
    }
    fds_.push_back(weak_fd_);
}

void Reactor::add_event_in_loop_thread(int fd, epoll_event ev)
{
    assert(is_loop_thread());
    int flag = EPOLL_CTL_ADD;
    bool ok = true;
    if(find(fds_.begin(), fds_.end(), fd) != fds_.end()){
        ok = false;
        flag = EPOLL_CTL_MOD;
    }

    if(epoll_ctl(epollfd_, flag, fd, &ev) != 0){
        ERROR_LOG << "epoll_ctl error, fd[" << fd << "], err = " << strerror(errno);
        return ;
    }
    if(ok){
        fds_.push_back(fd);
    }
    DEBUG_LOG << "add fd[" << fd << "]";
}

void Reactor::del_event_in_loop_thread(int fd)
{
    auto it = find(fds_.begin(), fds_.end(), fd);
    if(it == fds_.end()){
        DEBUG_LOG << "can't find fd[" << fd << "]";
        return ;
    }
    int flag = EPOLL_CTL_DEL;

    if((epoll_ctl(epollfd_, flag, fd, nullptr)) != 0){
        ERROR_LOG << "epoll_ctl error, fd[" << fd << "], err = " << strerror(errno);
    }

    fds_.erase(it);
    DEBUG_LOG << "del fd[" << fd << "]";
}

void Reactor::loop()
{
    assert(is_loop_thread());
    if(is_looping_) return ;
    is_looping_ = true;
    stop_flag_ = false;

    Coroutine *cor_1st = nullptr;

    while(!stop_flag_){
        const int MAX_EVENT = 10;
        epoll_event re_event[MAX_EVENT + 1];

        if(cor_1st){
            Coroutine::resume(cor_1st);
            cor_1st = NULL;
        }

        // 非主线程（io线程），从任务队列恢复协程
        if(reactor_type_ != MainReactor){
            FdEvent *ptr = NULL;
            while(1){
                ptr = CoroutineTaskQue::get_cor_task_que() -> pop();
                if(ptr){
                    ptr -> set_reactor(this);
                    Coroutine::resume(ptr -> get_cor());
                }
                else{
                    break;
                }
            }
        }

        // 执行本地回调任务
        Mutex::Lock lock(mtx_);
        std::vector<std::function<void()>> tmp_tasks;
        tmp_tasks.swap(pending_tasks_);
        lock.unlock();
        for(size_t i = 0; i < tmp_tasks.size(); i ++){
            if(tmp_tasks[i]){
                tmp_tasks[i]();
            }
        }

        // 等待事件触发
        int t = epoll_wait(epollfd_, re_event, MAX_EVENT, max_epoll_timeout_tl_);

        if(t < 0){
            ERROR_LOG << "epoll_wait error, err = " << strerror(errno);
        }
        // 处理epoll返回的事件
        else{
            for(int i = 0; i < t; i ++){
                epoll_event ev = re_event[i];
                // weakup事件
                if(ev.data.fd == weak_fd_ && (ev.events & READ)){
                    char buf[8];
                    while(1){
                        if(g_sys_read_func(weak_fd_, buf, 8) == -1 && errno == EAGAIN){
                            break;
                        }
                    }
                }
                // 普通fd
                else{
                    FdEvent *ptr = (FdEvent *)ev.data.ptr;
                    if(ptr != nullptr){
                        int fd = ptr -> get_fd();
                        // 未知事件
                        if((!(ev.events & EPOLLIN)) && (!(ev.events & EPOLLOUT))){
                            ERROR_LOG << "socket [" << fd << "] occur other unknow event: [" << ev.events << "], need unregister it";
                            del_event_in_loop_thread(fd);
                        }
                        // 若该fd绑定了协程
                        // 如果是 SubReactor：不直接 resume，而是将其任务推入任务队列；
                        // 如果是 MainReactor：直接 resume 协程。
                        else{
                            if(ptr -> get_cor()){
                                if(!cor_1st){
                                    cor_1st = ptr -> get_cor();
                                    continue;
                                }
                                if(reactor_type_ == SubReactor){
                                    del_event_in_loop_thread(fd);
                                    ptr -> set_reactor(NULL);
                                    CoroutineTaskQue::get_cor_task_que() -> push(ptr);
                                }
                                else{
                                    Coroutine::resume(ptr -> get_cor());
                                    if(cor_1st){
                                        cor_1st = NULL;
                                    }
                                }
                            }
                            // 非协程/回调模型
                            // 将回调压入本地任务队列
                            else{
                                std::function<void()> read_cb;
                                std::function<void()> write_cb;
                                read_cb = ptr -> get_cb(READ);
                                write_cb = ptr -> get_cb(WRITE);

                                if(fd == timer_fd_){
                                    read_cb();
                                    continue;
                                }
                                if(ev.events & EPOLLIN){
                                    Mutex::Lock lock(mtx_);
                                    pending_tasks_.push_back(read_cb);
                                }
                                if(ev.events & EPOLLOUT){
                                    Mutex::Lock lock(mtx_);
                                    pending_tasks_.push_back(write_cb);
                                }
                            }
                        }
                    }      
                }
            }

            std::map<int, epoll_event> tmp_add;
            std::vector<int> tmp_del;
            {
                Mutex::Lock lock(mtx_);
                tmp_add.swap(pending_add_fds_);
                pending_add_fds_.clear();
                tmp_del.swap(pending_del_fds_);
                pending_del_fds_.clear();
            }

            for(auto it = tmp_add.begin(); it != tmp_add.end(); it ++){
                add_event_in_loop_thread((*it).first, (*it).second);
            }
            for(auto it = tmp_del.begin(); it != tmp_del.end(); it ++){
                del_event_in_loop_thread((*it));
            }
        }
    }

    DEBUG_LOG << "reactor loop end";
    is_looping_ = false;
}

void Reactor::stop()
{
    if(!stop_flag_ && is_looping_){
        stop_flag_ = true;
        weakup();
    }
}

void Reactor::add_task(std::function<void()> task, bool isweakup)
{
    {
        Mutex::Lock lock(mtx_);
        pending_tasks_.push_back(task);
    }
    if(isweakup) weakup();
}

void Reactor::add_task(std::vector<std::function<void()>> task, bool isweakup)
{
    if(task.size() == 0){
        return ;
    }
    {
        Mutex::Lock lock(mtx_);
        pending_tasks_.insert(pending_tasks_.end(), task.begin(), task.end());
    }
    if(isweakup) weakup();
}

void Reactor::add_cor(Coroutine::ptr cor, bool isweakup)
{
    add_task([cor](){
        Coroutine::resume(cor.get());
    }, isweakup);
}

Timer *Reactor::get_timer()
{
    if(!timer_){
        timer_ = new Timer(this);
        timer_fd_ = timer_ -> get_fd();
    }
    return timer_;
}

pid_t Reactor::get_tid()
{
    return tid_;
}

void Reactor::set_reactor_type(ReactorType type)
{
    reactor_type_ = type;
}

CoroutineTaskQue* CoroutineTaskQue::get_cor_task_que()
{
    if(!cor_task_que_tl_){
        cor_task_que_tl_ = new CoroutineTaskQue();
    }
    return cor_task_que_tl_;
}

void CoroutineTaskQue::push(FdEvent *cor)
{
    Mutex::Lock lock(mtx_);
    task_.push(cor);
    lock.unlock();
}

FdEvent* CoroutineTaskQue::pop()
{
    FdEvent *fe = nullptr;
    Mutex::Lock lock(mtx_);
    if(task_.size() >= 1){
        fe = task_.front();
        task_.pop();
    }
    lock.unlock();

    return fe;
}

}
