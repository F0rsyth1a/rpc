#include<queue>
#include<vector>

#include"abstract_slot.h"
#include"tcp_conn.h"
#include"tcp_conn_time_wheel.h"
#include"../timer.h"

namespace tinyrpc
{

TcpTimeWheel::TcpTimeWheel(Reactor* r, int cnt, int interval) :
    reactor_(r),
    bucket_cnt_(cnt),
    interval_(interval)
{
    for(int i = 0; i < cnt; i ++){
        std::vector<TcpConnSlot::ptr> tmp;
        wheel_.push(tmp);
    }

    ev_ = std::make_shared<TimerEvent>(interval_ * 1000, true, std::bind(&TcpTimeWheel::loop_func, this));
    reactor_ -> get_timer() -> add_timer_event(ev_);
}

void TcpTimeWheel::loop_func()
{
    wheel_.pop();
    std::vector<TcpConnSlot::ptr> tmp;
    wheel_.push(tmp);
}

void TcpTimeWheel::fresh(TcpConnSlot::ptr slot)
{
    DEBUG_LOG << "fresh conn";
    wheel_.back().emplace_back(slot);
}

}