#ifndef NET_TCP_TCPCONNTIMEWHEEL_H
#define NET_TCP_TCPCONNTIMEWHEEL_H

#include<queue>
#include<vector>

#include"abstract_slot.h"
#include"../reactor.h"
#include"../timer.h"

namespace tinyrpc
{

class TcpConnection;

class TcpTimeWheel
{
public:
    typedef std::shared_ptr<TcpTimeWheel> ptr;
    typedef AbstractSlot<TcpConnection> TcpConnSlot;

    TcpTimeWheel(Reactor* r, int cnt, int interval = 10);

    ~TcpTimeWheel();

    void fresh(TcpConnSlot::ptr slot);

    void loop_func();

private:
    Reactor* reactor_ {nullptr};
    int bucket_cnt_ {0};
    int interval_ {0};

    TimerEvent::ptr ev_;
    std::queue<std::vector<TcpConnSlot::ptr>> wheel_;
};

}

#endif