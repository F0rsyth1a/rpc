#include<pthread.h>
#include<memory>

#include"mutex.h"
#include"log.h"
#include"../net/reactor.h"
#include"../coroutine/coroutine.h"
#include"../coroutine/coroutine_hook.h"

namespace tinyrpc
{

CoroutineMutex::CoroutineMutex(){}

CoroutineMutex::~CoroutineMutex()
{
    if(lock_) unlock();
}

void CoroutineMutex::lock()
{
    if(Coroutine::is_main_cor()){
        ERROR_LOG << "main cor can't use cor_mutex";
        return ;
    }

    Coroutine *cor = Coroutine::get_cur_cor();

    Mutex::Lock lock(mtx_);
    if(!lock_){
        lock_ = true;
        DEBUG_LOG << "cor succeed get cor_mutex";
        lock.unlock();
    }
    else{
        sleep_cors_.push(cor);
        auto tmp = sleep_cors_;
        lock.unlock();

        DEBUG_LOG << "cor yield, pending cor_mutex, current sleep queue exist " << tmp.size() << "] cors";

        Coroutine::yield();
    }
}

void CoroutineMutex::unlock()
{
    if(Coroutine::is_main_cor()){
        ERROR_LOG << "main cor can't use cor_mutex";
        return;
    }

    Mutex::Lock lock(mtx_);
    if(lock_){
        lock_ = false;
        if(sleep_cors_.empty()) return;

        Coroutine *cor = sleep_cors_.front();
        sleep_cors_.pop();
        lock.unlock();

        if(cor){
            DEBUG_LOG << "cor unlock, now resume cor[" << cor -> get_cor_id() << "]";

            Reactor::get_reactor() -> add_task([cor](){
                Coroutine::resume(cor);
            }, true);
        }
    }
}

}