#include<sys/timerfd.h>
#include<sys/time.h>
#include<assert.h>
#include<string.h>
#include<vector>
#include<functional>
#include<map>

#include"../comm/log.h"
#include"../comm/mutex.h"
#include"../coroutine/coroutine_hook.h"
#include"timer.h"
#include"fd_event.h"

extern read_func_ptr_t g_sys_read_func;

namespace tinyrpc
{

int64_t get_now_ms()
{
    timeval t;
    gettimeofday(&t, nullptr);
    return t.tv_sec * 1000 + t.tv_usec / 1000;
}

Timer::Timer(Reactor *r) : FdEvent(r)
{
    fd_ = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    DEBUG_LOG << "timer fd = " << fd_;
    if(fd_ == -1){
        DEBUG_LOG << "timerfd_create error";
    }
    read_cb_ = std::bind(&Timer::on_timer, this);
    add_listen_event(READ);
}

Timer::~Timer()
{
    unregister_from_reactor();
    close(fd_);
}

void Timer::add_timer_event(TimerEvent::ptr ev, bool reset)
{
    RWMutex::WriteLock lock(event_mtx_);
    bool flag = false;
    if(pending_events_.empty()){
        flag = true;
    }
    else{
        if(ev -> arrive_time_ < (*pending_events_.begin()).second -> arrive_time_){
            flag = true;
        }
    }
    pending_events_.emplace(ev -> arrive_time_, ev);
    lock.unlock();

    if(flag && reset){
        DEBUG_LOG << "need reset timer";
        reset_arrive_time();
    }
}

void Timer::del_timer_event(TimerEvent::ptr ev)
{
    ev -> is_cancled_ = true;

    RWMutex::WriteLock lock(event_mtx_);
    auto l = pending_events_.lower_bound(ev -> arrive_time_);
    auto r = pending_events_.upper_bound(ev -> arrive_time_);
    auto it = l;
    for( ; it != r; it ++){
        if(it -> second == ev){
            DEBUG_LOG << "find it! del it. src arrive time = " << ev -> arrive_time_;
            break;
        }
    }
    if(it != pending_events_.end()){
        pending_events_.erase(it);
    }
    lock.unlock();
    DEBUG_LOG << "del timer event succeed, src arrive time = " << ev -> arrive_time_;
}

void Timer::reset_arrive_time()
{
    RWMutex::ReadLock lock(event_mtx_);
    std::multimap<int64_t, TimerEvent::ptr> tmp = pending_events_;
    lock.unlock();

    if(tmp.size() == 0){
        DEBUG_LOG << "pending_event size == 0";
        return ;
    }

    int64_t now = get_now_ms();
    auto it = tmp.begin();
    if((*it).first < now){
        DEBUG_LOG << "all timer event has already expire";
        return ;
    }
    int64_t interval = (*it).first - now;

    itimerspec tval;
    memset(&tval, 0, sizeof tval);
    timespec ts;
    memset(&ts, 0, sizeof ts);
    ts.tv_sec = interval / 1000;
    ts.tv_nsec = (interval % 1000) * 1e6;
    tval.it_value = ts;

    if(timerfd_settime(fd_, 0, &tval, nullptr) != 0){
        ERROR_LOG << "timer_settime error, interval = " << interval;
    }
}

void Timer::on_timer()
{
    char buf[8];
    while(1){
        if((g_sys_read_func(fd_, buf, 8) == -1) && errno == EAGAIN) break;
    }

    int64_t now = get_now_ms();
    RWMutex::WriteLock lock(event_mtx_);

    std::vector<TimerEvent::ptr> tmps;
    std::vector<std::pair<int64_t, std::function<void()>>> tasks;

    auto it = pending_events_.begin();
    for( ; it != pending_events_.end(); it ++){
        if((*it).first <= now && !((*it).second -> is_cancled_)){
            tmps.push_back((*it).second);
            tasks.push_back({(*it).second -> arrive_time_, (*it).second -> task_});
        }
        else{
            break;
        }
    }

    pending_events_.erase(pending_events_.begin(), it);

    lock.unlock();

    for(const auto &it : tmps){
        if(it -> is_repeated_){
            it -> reset_time();
            add_timer_event(it, false);
        }
    }

    reset_arrive_time();

    for(auto i : tasks){
        i.second();
    }
}

}