#include<vector>
#include<sys/mman.h>

#include"../comm/config.h"
#include"../comm/log.h"
#include"../comm/mutex.h"
#include"coroutine_pool.h"
#include"coroutine.h"

namespace tinyrpc
{

extern tinyrpc::Config::ptr gRpcConf;

static CoroutinePool *cor_pool_ptr_t_ = nullptr;

CoroutinePool *get_cor_pool()
{
    if(!cor_pool_ptr_t_){
        cor_pool_ptr_t_ = new CoroutinePool(gRpcConf -> cor_pool_sz_, gRpcConf -> cor_stk_sz_);
    }
    return cor_pool_ptr_t_;
}

CoroutinePool::CoroutinePool(int pool_sz, int stk_sz) : pool_sz_(pool_sz), stk_sz_(stk_sz)
{
    Coroutine::get_cur_cor();
    
    memory_pool_.push_back(std::make_shared<Memory>(stk_sz, pool_sz));
    Memory::ptr tmp = memory_pool_[0];

    for(int i = 0; i < pool_sz; i ++){
        Coroutine::ptr cor = std::make_shared<Coroutine>(stk_sz, tmp -> get_block());
        cor -> set_idx(i);
        cor -> set_owner_block(tmp.get());

        free_cors_.push_back({cor, false});
        free_idx_.push(i);
    }
}

CoroutinePool::~CoroutinePool(){}

Coroutine::ptr CoroutinePool::get_cor_instance()
{
    Mutex::Lock lock(mtx_);
    // 在协程池中找空闲协程
    // for(int i = 0; i < pool_sz_; i ++){
    //     if(!free_cors_[i].first -> get_is_in_cofunc() && !free_cors_[i].second){
    //         free_cors_[i].second = true;
    //         Coroutine::ptr cor = free_cors_[i].first;
    //         lock.unlock();
    //         return cor;
    //     }
    // }
    if(!free_idx_.empty()){
        int idx = free_idx_.front();
        free_idx_.pop();
        Coroutine::ptr cor = free_cors_[idx].first;
        free_cors_[idx].second = true;
        lock.unlock();
        return cor;
    }

    // 在内存池中找空闲内存块创建新协程
    for(size_t i = 1; i < memory_pool_.size(); i ++){
        char *tmp = memory_pool_[i] -> get_block();
        if(tmp){
            Coroutine::ptr cor = std::make_shared<Coroutine>(stk_sz_, tmp);
            cor -> set_owner_block(memory_pool_[i].get());
            return cor;
        }
    }

    // 扩容内存块
    Memory::ptr mem = std::make_shared<Memory>(stk_sz_, pool_sz_);
    Coroutine::ptr cor = std::make_shared<Coroutine>(stk_sz_, memory_pool_.back() -> get_block());
    memory_pool_.push_back(mem);
    cor -> set_owner_block(mem.get());

    return cor;
}

void CoroutinePool::back_cor(Coroutine::ptr cor)
{
    int idx = cor -> get_idx();
    if(idx >= 0 && idx < pool_sz_){
        free_cors_[idx].second = false;
        free_idx_.push(idx);
    }
    else{
        // for(size_t i = 1; i < memory_pool_.size(); i ++){
        //     if(memory_pool_[i] -> has_block(cor -> get_stk_ptr())){
        //         memory_pool_[i] -> back_block(cor -> get_stk_ptr());
        //     }
        // }
        cor -> get_owner_block() -> back_block(cor -> get_stk_ptr());
    }
}

}