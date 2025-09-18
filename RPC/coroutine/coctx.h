#ifndef COROUTINE_COCTX_H
#define COROUTINE_COCTX_H

namespace tinyrpc
{
    enum {
        // 栈底指针
        kRBP = 6,
        // 第一/二个参数
        kRDI = 7,
        kRSI = 8,
        // 返回地址
        kRETAddr = 9,
        // 栈顶指针
        kRSP = 13,
    };

    struct coctx{
        void *regs[14];
    };

    extern "C" {
        extern void coctx_swap(coctx *, coctx *) asm("coctx_swap");
    };
}


#endif