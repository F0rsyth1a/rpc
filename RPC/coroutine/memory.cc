#include<memory>
#include<sys/mman.h>
#include<assert.h>
#include<stdlib.h>

#include"../comm/log.h"
#include"memory.h"

namespace tinyrpc
{

Memory::Memory(int block_sz, int block_cnt) : block_sz_(block_sz), block_cnt_(block_cnt)
{
    sz_ = block_cnt_ * block_sz_;
    start_ = (char *)malloc(sz_);
    assert(start_ != nullptr);
    INFO_LOG << "success malloc " << sz_ << " bytes memory";
    end_ = start_ + sz_ - 1;
    blocks_.resize(block_cnt_);
    for(size_t i = 0; i < blocks_.size(); i ++){
        blocks_[i] = false;
    }
    ref_cnt_ = 0;
}

Memory::~Memory()
{
    if(!start_ || start_ == (void *)-1){
        return;
    }
    free(start_);
    INFO_LOG << "~success free" << sz_ << " bytes memory";
    start_ = NULL;
    ref_cnt_ = 0;
}

char *Memory::get_block()
{
    int t = -1;
    Mutex::Lock lock(mtx_);
    for(size_t i = 0; i < blocks_.size(); i ++){
        if(blocks_[i] == false){
            blocks_[i] = true;
            t = i;
            break;
        }
    }
    lock.unlock();
    if(t == -1){
        return NULL;
    }
    ref_cnt_ ++;
    return start_ + t * block_sz_;
}

bool Memory::has_block(char *s)
{
    return ((s >= start_) && (s <= end_));
}

void Memory::back_block(char *s)
{
    if(!has_block(s)){
        ERROR_LOG << "error, this block is not belong to this memory";
        return ;
    }
    int i = (s - start_) / block_sz_;
    Mutex::Lock lock(mtx_);
    blocks_[i] = false;
    lock.unlock();
    ref_cnt_ --;
}

}