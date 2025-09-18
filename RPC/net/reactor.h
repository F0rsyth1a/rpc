#ifndef NET_EVENT_LOOP_H
#define NET_EVENT_LOOP_H

#include<sys/socket.h>
#include<sys/types.h>
#include<vector>
#include<atomic>
#include<map>
#include<functional>
#include<queue>

#include"../comm/mutex.h"
#include"../coroutine/coroutine.h"
#include"fd_event.h"

namespace tinyrpc
{

enum ReactorType
{
    MainReactor = 1,
    SubReactor = 2
};

class FdEvent;
class Timer;

class Reactor
{
public:
    typedef std::shared_ptr<Reactor> ptr;
    explicit Reactor();
    ~Reactor();
    
    void add_event(int fd, epoll_event ev, bool isweakup = true);

    void del_event(int fd, bool isweakup = true);

    void add_task(std::function<void()> task, bool isweakup = true);

    void add_task(std::vector<std::function<void()>> task, bool isweakup = true);

    void add_cor(tinyrpc::Coroutine::ptr cor, bool isweakup = true);

    void weakup();

    void loop();

    void stop();

    Timer *get_timer();

    pid_t get_tid();

    void set_reactor_type(ReactorType v);

    static Reactor *get_reactor()    ;

private:
    void add_weakup_fd();

    bool is_loop_thread() const;

    void add_event_in_loop_thread(int fd, epoll_event ev);

    void del_event_in_loop_thread(int fd);

    int epollfd_ {-1};
    int weak_fd_ {-1};
    int timer_fd_ {-1};
    bool stop_flag_ {false};
    bool is_looping_ {false};
    bool is_init_timer {false};
    pid_t tid_ {0};

    Mutex mtx_;

    std::vector<int> fds_;
    std::atomic<int> fd_sz_;

    std::map<int, epoll_event> pending_add_fds_;
    std::vector<int> pending_del_fds_;
    std::vector<std::function<void()>> pending_tasks_;

    Timer *timer_ {nullptr};

    ReactorType reactor_type_ {SubReactor};
};

class CoroutineTaskQue
{
public:
    static CoroutineTaskQue *get_cor_task_que();
    void push(FdEvent *fd);
    FdEvent *pop();

private:
    std::queue<FdEvent *> task_;
    Mutex mtx_;
};

}

#endif