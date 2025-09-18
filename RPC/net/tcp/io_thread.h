#ifndef NET_TCP_IOTHREAD_H
#define NET_TCP_IOTHREAD_H

#include<memory>
#include<map>
#include<atomic>
#include<functional>
#include<semaphore.h>

#include"../reactor.h"
#include"tcp_conn_time_wheel.h"
#include"../../coroutine/coroutine.h"

namespace tinyrpc
{

class TcpServer;

class IOThread
{

public:
    typedef std::shared_ptr<IOThread> ptr;

    IOThread();
    ~IOThread();

    Reactor* get_reactor();

    void add_client(TcpConnection* tcp_conn);

    pthread_t get_pthread_id();

    void set_thread_idx(const int idx);
    
    int get_thread_idx();

    sem_t* get_start_sem();

    static IOThread* get_cur_IOThread();

private:
    Reactor* reactor_ {nullptr};
    pthread_t thread_ {0};
    pid_t tid_ {-1};
    TimerEvent::ptr timer_ev_ {nullptr};
    int idx_ {-1};

    sem_t init_sem_;
    sem_t statr_sem_;
};

class IOThreadPool
{

public:
    typedef std::shared_ptr<IOThreadPool> ptr;

    IOThreadPool(int sz);
    
    void start()

}

}

#endif