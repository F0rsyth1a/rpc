#include<fcntl.h>
#include<unistd.h>

#include"fd_event.h"

namespace tinyrpc
{

static FdEventContainer *g_FdEventContainer = nullptr;

FdEvent::FdEvent(Reactor *r, int fd) : reactor_(r), fd_(fd)
{
    if(r == nullptr){
        ERROR_LOG << "reactor is nullptr";
    }
}

FdEvent::FdEvent(int fd) : fd_(fd) {}

FdEvent::~FdEvent() {}

void FdEvent::handle_event(int flag)
{
    if(flag == READ){
        read_cb_();
    }
    else if(flag == WRITE){
        write_cb_();
    }
    else{
        ERROR_LOG << "error flag : " << flag;
    }
}

void FdEvent::set_cb(IOEvent flag, std::function<void()> cb)
{
    if(flag == READ){
        read_cb_ = cb;
    }
    else if(flag == WRITE){
        write_cb_ = cb;
    }
    else{
        ERROR_LOG << "error flag : " << flag;
    }
}

std::function<void()> FdEvent::get_cb(IOEvent flag) const
{
    if(flag == READ){
        return read_cb_;
    }
    else if(flag == WRITE){
        return write_cb_;
    }
    return nullptr;
}

void FdEvent::add_listen_event(IOEvent ev)
{
    if(listen_event_ & ev){
        DEBUG_LOG << "already has this event";
        return ;
    }
    listen_event_ |= ev;
    update_to_reactor();
}

void FdEvent::del_listen_event(IOEvent ev)
{
    if(listen_event_ & ev){
        listen_event_ &= ~ev;
        update_to_reactor();
        return ;
    }
    DEBUG_LOG << "this event not exist";
}

void FdEvent::update_to_reactor()
{
    epoll_event ev;
    ev.events = listen_event_;
    ev.data.ptr = this;
    if(!reactor_){
        reactor_ = Reactor::get_reactor();
    }

    reactor_ -> add_event(fd_, ev);
}

void FdEvent::unregister_from_reactor()
{
    if(!reactor_){
        reactor_ = Reactor::get_reactor();
    }
    reactor_ -> del_event(fd_);
    listen_event_ = 0;
    read_cb_ = write_cb_ = nullptr;
}

int FdEvent::get_fd() const
{
    return fd_;
}

void FdEvent::set_fd(const int fd)
{
    fd_ = fd;
}

int FdEvent::get_listen_event() const
{
    return listen_event_;
}

Reactor *FdEvent::get_reactor() const
{
    return reactor_;
}

void FdEvent::set_reactor(Reactor *r)
{
    reactor_ = r;
}

void FdEvent::set_nonblock()
{
    if(fd_ == -1){
        ERROR_LOG << "error! fd == -1";
        return ;
    }

    int flag = fcntl(fd_, F_GETFL, 0);
    if(flag & O_NONBLOCK){
        DEBUG_LOG << "fd already set nonblock";
        return ;
    }

    fcntl(fd_, F_SETFL, flag | O_NONBLOCK);
    flag = fcntl(fd_, F_GETFL, 0);
    if(!(flag & O_NONBLOCK)){
        ERROR_LOG << "set fd nonblock error";
    }
}

bool FdEvent::is_nonblock()
{
    if(fd_ == -1){
        ERROR_LOG << "error! fd == -1";
        return false;
    }
    return (fcntl(fd_, F_GETFL, 0) & O_NONBLOCK);
}

void FdEvent::set_cor(Coroutine *cor)
{
    cor_ = cor;
}

void FdEvent::clear_cor()
{
    cor_ = nullptr;
}

Coroutine *FdEvent::get_cor()
{
    return cor_;
}

FdEvent::ptr FdEventContainer::get_fd_event(int fd)
{
    RWMutex::ReadLock rlock(mtx_);
    if(fd < static_cast<int>(fds_.size())){
        FdEvent::ptr t = fds_[fd];
        rlock.unlock();
        return t;
    }
    rlock.unlock();

    RWMutex::WriteLock wlock(mtx_);
    int n = (int)(fd * 1.5);
    for(int i = fds_.size(); i < n; i ++){
        fds_.push_back(std::make_shared<FdEvent>(i));
    }
    FdEvent::ptr t = fds_[fd];
    wlock.unlock();
    return t;
}

FdEventContainer::FdEventContainer(int sz)
{
    for(int i = 0; i < sz;i ++){
        fds_.push_back(std::make_shared<FdEvent>(i));
    }
}

FdEventContainer *FdEventContainer::get_fd_container()
{
    if(g_FdEventContainer == nullptr){
        g_FdEventContainer = new FdEventContainer(1000);
    }
    return g_FdEventContainer;
}

}