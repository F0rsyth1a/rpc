#ifndef COROUTINE_COROUTINE_H
#define COROUTINE_COROUTINE_H

#include<memory>
#include<functional>

#include"coctx.h"
#include"../comm/run_time.h"
#include"memory.h"

namespace tinyrpc
{
    
int  get_coroutine_idx();
// 与运行时绑定
RunTime *get_cur_runtime();
void set_cur_runtime(RunTime *v);

class Coroutine{
public:
    typedef std::shared_ptr<Coroutine> ptr;

    Coroutine(int sz, char *stk_ptr);
    Coroutine(int sz, char *stk_ptr, std::function<void()> cb);
    ~Coroutine();
    bool set_callback(std::function<void()> cb);
    int get_cor_id() const {return cor_id_;}
    void set_is_in_cofunc(const bool v) {is_in_cofunc_ = v;}
    bool get_is_in_cofunc() const {return is_in_cofunc_;}
    RunTime *get_runtime() {return &run_time_;}
    std::string get_msg_no() {return msg_no_;}
    void set_msg_no(const std::string &msg_no) {msg_no_ = msg_no;}
    void set_idx(int idx) {idx_ = idx;}
    int get_idx() {return idx_;}
    char *get_stk_ptr() {return stk_sp_;}
    int get_stk_sz() {return stk_sz_;}
    void set_can_resume(bool v) {can_resume_ = v;}
    void set_owner_block(Memory *v) {owner_block_ = v;}
    Memory *get_owner_block() const {return owner_block_;}

    static void yield();
    static void resume(Coroutine *cor);
    static Coroutine *get_cur_cor();
    static Coroutine *get_main_cor();
    static bool is_main_cor();

    // 协程执行体
    std::function<void()> cb_;

private:
    Coroutine();
    // 协程 ID
    int cor_id_ {0};
    // 协程上下文
    coctx coctx_;  
    // 协程栈大小 
    int stk_sz_ {0};
    // 协程栈指针
    char *stk_sp_ {NULL};
    // 是否处于协程函数中（执行中标记）
    bool is_in_cofunc_ {false};
    // 请求编号
    std::string msg_no_;
    // 运行时上下文
    RunTime run_time_;
    // 是否允许恢复执行
    bool can_resume_ {true};
    int idx_ {-1};
    // 所属的内存块
    Memory *owner_block_ {nullptr};
};

}

#endif