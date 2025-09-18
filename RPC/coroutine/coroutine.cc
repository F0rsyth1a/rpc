#include<stdlib.h>
#include<assert.h>
#include<string.h>
#include<atomic>

#include"coroutine.h"
#include"../comm/run_time.h"
#include"../comm/log.h"

namespace tinyrpc
{

static thread_local Coroutine *main_cor_tl_ = NULL;

static thread_local Coroutine *cur_cor_tl_ = NULL;

static thread_local RunTime *cur_runtime_tl_ = NULL;

static std::atomic_int cor_cnt_tl_ {0};

static std::atomic_int cur_cor_id_tl_ {1};

int get_cor_idx()
{
    return cur_cor_id_tl_;
}

RunTime *get_cur_runtime()
{
    return cur_runtime_tl_;
}

void set_cur_runtime(RunTime *v)
{
    cur_runtime_tl_ = v;
}

void cofunc(Coroutine *co)
{
    if(co != nullptr){
        co -> set_is_in_cofunc(true);
        co -> cb_();
        co -> set_is_in_cofunc(false);
    }
    Coroutine::yield();
}

Coroutine::Coroutine()
{
    cor_id_ = 0;
    cor_cnt_tl_ ++;
    memset(&coctx_, 0, sizeof coctx_);
    cur_cor_tl_ = this;
}

Coroutine::Coroutine(int sz, char *stk_ptr) : stk_sz_(sz), stk_sp_(stk_ptr)
{
    assert(stk_ptr);
    if(!main_cor_tl_){
        main_cor_tl_ = new Coroutine();
    }
    cor_id_ = cur_cor_id_tl_ ++;
    cor_cnt_tl_ ++;
}

Coroutine::Coroutine(int sz, char *stk_ptr, std::function<void()> cb) : stk_sz_(sz), stk_sp_(stk_ptr)
{
    assert(stk_sp_);
    if(!main_cor_tl_){
        main_cor_tl_ = new Coroutine();
    }
    set_callback(cb);
    cor_id_ = cur_cor_id_tl_ ++;
    cor_cnt_tl_ ++;
}

bool Coroutine::set_callback(std::function<void()> cb)
{
    if((this == main_cor_tl_)){
        ERROR_LOG << "main corountine cant set callback";
        return false;
    }
    if(is_in_cofunc_){
        ERROR_LOG << "this coroutine is in cofunction";
        return false;
    }

    cb_ = cb;

    // 设置栈顶地址，进行 16 字节对齐
    char *top = stk_sp_ + stk_sz_;
    top = reinterpret_cast<char *>(reinterpret_cast<unsigned long>(top) & -16LL);

    memset(&coctx_, 0, sizeof coctx_);
    // 设置关键寄存器值
    coctx_.regs[kRSP] = top;
    coctx_.regs[kRBP] = top;
    coctx_.regs[kRETAddr] = reinterpret_cast<char *>(cofunc);
    coctx_.regs[kRDI] = reinterpret_cast<char *>(this);

    can_resume_ = true;

    return true;
}

Coroutine::~Coroutine()
{
    //Coroutine不是栈空间所有者，不参与释放
    cor_cnt_tl_ --;
}

Coroutine* Coroutine::get_cur_cor()
{
    if(cur_cor_tl_ == nullptr){
        main_cor_tl_ = new Coroutine();
        cur_cor_tl_ = main_cor_tl_;
    }
    return cur_cor_tl_;
}

Coroutine* Coroutine::get_main_cor()
{
    if(main_cor_tl_ == nullptr){
        main_cor_tl_ = new Coroutine();
    }
    return main_cor_tl_;
}

bool Coroutine::is_main_cor()
{
    return main_cor_tl_ == nullptr || cur_cor_tl_ == main_cor_tl_;
}

void Coroutine::yield()
{
    if(main_cor_tl_ == nullptr){
        ERROR_LOG << "main coroutine is nullptr";
        return ;
    }
    if(cur_cor_tl_ == main_cor_tl_){
        ERROR_LOG << "current coroutine is main coroutine";
        return ;
    }
    Coroutine *co = cur_cor_tl_;
    cur_cor_tl_ = main_cor_tl_;
    cur_runtime_tl_ = NULL;
    coctx_swap(&(co -> coctx_), &(main_cor_tl_ -> coctx_));
}

void Coroutine::resume(Coroutine *co)
{
    if(cur_cor_tl_ != main_cor_tl_){
        ERROR_LOG << "swap error, current coroutine must be main corountine";
        return ;
    }
    if(!main_cor_tl_){
        ERROR_LOG << "main coroutine is nullptr";
        return ;
    }
    if(!co || !co -> can_resume_){
        ERROR_LOG << "pending coroutine is nullptr or cant resume";
        return ;
    }
    if(cur_cor_tl_ == co){
        DEBUG_LOG << "current coroutine is pending cor, need't swap";
        return ;
    }

    cur_cor_tl_ = co;
    cur_runtime_tl_ = co -> get_runtime();

    coctx_swap(&(main_cor_tl_ -> coctx_), &(co -> coctx_));
}

}
