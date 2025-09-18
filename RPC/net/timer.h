#ifndef NET_TIMER_H
#define NET_TIMER_H

#include<time.h>
#include<memory>
#include<map>
#include<functional>

#include"../comm/log.h"
#include"mutex"
#include"reactor.h"
#include"fd_event.h"

namespace tinyrpc
{

int64_t get_now_ms();

class TimerEvent
{
public:
    typedef std::shared_ptr<TimerEvent> ptr;
    TimerEvent(int64_t interval, bool repeated, std::function<void()>task) : interval_(interval), is_repeated_(repeated), task_(task)
    {
        arrive_time_ = get_now_ms() + interval_;
        DEBUG_LOG << "time event will occur at " << arrive_time_;
    }

    void reset_time()
    {
        arrive_time_ = get_now_ms() + interval_;
        is_cancled_ = false;
    }

    void wake()
    {
        is_cancled_ = false;
    }

    void cancle()
    {
        is_cancled_ = true;
    }

    void canle_repeated()
    {
        is_repeated_ = false;
    }

    int64_t arrive_time_;
    int64_t interval_;
    bool is_repeated_ {false};
    bool is_cancled_ {false};
    std::function<void()> task_;
};

class FdEvent;

class Timer : public tinyrpc::FdEvent
{
public:
    typedef std::shared_ptr<Timer> ptr;
    Timer(Reactor *v);
    ~Timer();

    void add_timer_event(TimerEvent::ptr tev, bool reset = true);

    void del_timer_event(TimerEvent::ptr tev);

    void reset_arrive_time();

    void on_timer();

private:
    std::multimap<int64_t, TimerEvent::ptr> pending_events_;
    RWMutex event_mtx_;
};

}

#endif