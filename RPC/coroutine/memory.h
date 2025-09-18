#ifndef COROUTINE_MEMORY_H
#define COROUTINE_MEMORY_H

#include<memory>
#include<atomic>
#include<vector>

#include"../comm/mutex.h"

namespace tinyrpc
{

class Memory
{
public:
    typedef std::shared_ptr<Memory> ptr;
    //  每个内存块大小，几个内存块
    Memory(int block_sz, int block_cnt);
    ~Memory();
    int get_ref_cnt()
    {
        return ref_cnt_;
    }
    //  内存块起始地址
    char *get_start()
    {
        return start_;
    }
    //  内存块终止地址
    char *get_end()
    {
        return end_;
    }
    //  获取内存块
    char *get_block();
    void back_block(char *s);
    //  判断地址是否属于内存块
    bool has_block(char *s);

private:
    int block_sz_ {0};
    int block_cnt_ {0};

    int sz_ {0};
    char *start_ {NULL};
    char *end_ {NULL};

    std::atomic<int> ref_cnt_ {0};
    std::vector<bool> blocks_;
    Mutex mtx_;
};

}

#endif