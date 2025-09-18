#ifndef COROUTINE_COROUTINE_POOL_H
#define COROUTINE_COROUTINE_POOL_H

#include<vector>
#include<queue>

#include"coroutine.h"
#include"../comm/mutex.h"
#include"memory.h"

namespace tinyrpc
{

class CoroutinePool
{
public:
    CoroutinePool(int pool_sz, int stk_sz = 1024 * 128);
    ~CoroutinePool();

    Coroutine::ptr get_cor_instance();
    void back_cor(Coroutine::ptr cor);

private:
    int pool_sz_ {0};
    int stk_sz_ {0};

    std::vector<std::pair<Coroutine::ptr, bool>> free_cors_;
    std::queue<int> free_idx_;

    Mutex mtx_;

    std::vector<Memory::ptr> memory_pool_;
};

CoroutinePool *get_cor_pool();

}

#endif