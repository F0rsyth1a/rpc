#ifndef NET_FD_EVENT_H
#define NET_FD_EVENT_H

#include<functional>
#include<memory>
#include<sys/socket.h>
#include<sys/epoll.h>
#include<assert.h>

#include"../comm/log.h"
#include"../comm/mutex.h"
#include"../coroutine/coroutine.h"
#include"reactor.h"

namespace tinyrpc
{

class Reactor;

enum IOEvent
{
    READ = EPOLLIN,
    WRITE = EPOLLOUT,
    ETModel = EPOLLET,
};

class FdEvent : public std::enable_shared_from_this<FdEvent>
{
public:
    typedef std::shared_ptr<FdEvent> ptr;
    FdEvent(tinyrpc::Reactor *reactor, int fd = -1);
    FdEvent(int fd);
    virtual ~FdEvent();
    void handle_event(int flag);
    void set_cb(IOEvent flag, std::function<void()> cb);
    std::function<void()> get_cb(IOEvent flag) const;
    void add_listen_event(IOEvent ev);
    void del_listen_event(IOEvent ev);
    void update_to_reactor();
    void unregister_from_reactor();
    int get_fd() const;
    void set_fd(const int fd);
    int get_listen_event() const;
    Reactor *get_reactor() const;
    void set_reactor(Reactor *v);
    void set_nonblock();
    bool is_nonblock();
    void set_cor(Coroutine *cor);
    Coroutine *get_cor();
    void clear_cor();

    Mutex mtx_;

protected:
    int fd_ {-1};
    std::function<void()> read_cb_;
    std::function<void()> write_cb_;

    int listen_event_ {0};
    Reactor *reactor_ {nullptr};
    Coroutine *cor_ {nullptr};
};

class FdEventContainer
{
public:
    FdEventContainer(int sz);
    FdEvent::ptr get_fd_event(int fd);

    static FdEventContainer *get_fd_container();

private:
    RWMutex mtx_;
    std::vector<FdEvent::ptr> fds_;
};

}

#endif