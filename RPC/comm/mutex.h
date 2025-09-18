#ifndef COMM_MUTEX_H
#define COMM_MUTEX_H

#include<pthread.h>
#include<memory>
#include<queue>

#include"../coroutine/coroutine.h"

namespace tinyrpc
{

template <class T>
struct RaiiLock
{
public:
    RaiiLock(T &mtx) : mtx_(mtx)
    {
        mtx_.lock();
        locked_ = true;
    }
    ~RaiiLock()
    {
        unlock();
    }
    void lock()
    {
        if(!locked_){
            mtx_.lock();
            locked_ = true;
        }
    }
    void unlock()
    {
        if(locked_){
            mtx_.unlock();
            locked = false;
        }
    }

private:
    T &mtx_;
    bool locked_;
};

template <class T>
struct ReadRaiiLock
{
public:
    ReadRaiiLock(T &mtx) : mtx(mtx)
    {
        mtx_.rdlock();
        locked_ = true;
    }
    ~ReadRaiiLock()
    {
        unlock();
    }
    void lock()
    {
        if(!locked_){
            mtx_.rdlock();
            locked_ = true;
        }
    }
    void unlock()
    {
        if(locked_){
            mtx_.unlock();
            locked = false;
        }
    }

private:
    T &mtx_;
    bool locked_;
};

template <class T>
struct WriteRaiiLock
{
public:
    WriteRaiiLock(T &mtx) : mtx(mtx)
    {
        mtx_.wrlock();
        locked_ = true;
    }
    ~WriteRaiiLock()
    {
        unlock();
    }
    void lock()
    {
        if(!locked_){
            mtx_.wrlock();
            locked_ = true;
        }
    }
    void unlock()
    {
        if(locked_){
            mtx_.unlock();
            locked = false;
        }
    }

private:
    T &mtx_;
    bool locked_;
};

class Mutex
{
public:
    typedef RaiiLock<Mutex> Lock;
    Mutex()
    {
        pthread_mutex_init(&mtx_, nullptr);
    }
    ~Mutex()
    {
        pthread_mutex_destroy(&mtx_);
    }
    void lock()
    {
        pthread_mutex_lock(&mtx_);
    }
    void unlock()
    {
        pthread_mutex_unlock(&mtx_);
    }
    pthread_mutex_t *get_mtx()
    {
        return &mtx_;
    }

private:
    pthread_mutex_t mtx_;
};

class RWMutex
{
public:
    typedef ReadRaiiLock<RWMutex> ReadLock;
    typedef WriteRaiiLock<RWMutex> WriteLock;
    RWMutex()
    {
        pthread_rwlock_init(&lock_, nullptr);
    }
    ~RWMutex()
    {
        pthread_rwlock_destroy(&lock_);
    }
    void rdlock()
    {
        pthread_rwlock_rdlock(&lock_);
    }
    void wrlock()
    {
        pthread_rwlock_wrlock(&lock_);
    }
    void unlock()
    {
        pthread_rwlock_unlock(&lock_);
    }

private:
    pthread_rwlock_t lock_;    
};

class CoroutineMutex
{
public:
    typedef RaiiLock<CoroutineMutex> Lock;
    CoroutineMutex();
    ~CoroutineMutex();
    void lock();
    void unlock();

private:
    bool lock_ {false};
    Mutex mtx_;
    std::queue<Coroutine *> sleep_cors_;
};

}

#endif