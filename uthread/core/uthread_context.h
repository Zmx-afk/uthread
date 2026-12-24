#ifndef UTHREAD_CONTEXT_H
#define UTHREAD_CONTEXT_H

#define CTX_RSP 0
#define CTX_RIP 8
#define CTX_RBX 16
#define CTX_RBP 24
#define CTX_RDI 32
#define CTX_RSI 40
#define CTX_R12 48
#define CTX_R13 56
#define CTX_R14 64
#define CTX_R15 72
#define CTX_MXCSR 80
#define CTX_X87CW 84
#define CTX_XMM 96
#define CTX_STACK_BASE 256
#define CTX_STACK_LIMIT 264

#define TIB_STACK_BASE 8
#define TIB_STACK_LIMIT 16

#ifndef __ASSEMBLER__
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uintptr_t rsp;
    uintptr_t rip;
    uintptr_t rbx;
    uintptr_t rbp;
    uintptr_t rdi;
    uintptr_t rsi;
    uintptr_t r12;
    uintptr_t r13;
    uintptr_t r14;
    uintptr_t r15;
    uint32_t mxcsr;
    uint16_t x87cw;
    _Alignas(16) unsigned char xmm[10][16];
    void *stack_base;
    void *stack_limit;
} uthread_context;

#define CHECK_OFFSET(member, offset) _Static_assert(offsetof(uthread_context, member) == offset, #member " offset")
CHECK_OFFSET(rsp, CTX_RSP);
CHECK_OFFSET(rip, CTX_RIP);
CHECK_OFFSET(rbx, CTX_RBX);
CHECK_OFFSET(rbp, CTX_RBP);
CHECK_OFFSET(rdi, CTX_RDI);
CHECK_OFFSET(rsi, CTX_RSI);
CHECK_OFFSET(r12, CTX_R12);
CHECK_OFFSET(r13, CTX_R13);
CHECK_OFFSET(r14, CTX_R14);
CHECK_OFFSET(r15, CTX_R15);
CHECK_OFFSET(mxcsr, CTX_MXCSR);
CHECK_OFFSET(x87cw, CTX_X87CW);
CHECK_OFFSET(xmm, CTX_XMM);
CHECK_OFFSET(stack_base, CTX_STACK_BASE);
CHECK_OFFSET(stack_limit, CTX_STACK_LIMIT);
#undef CHECK_OFFSET

void uthread_switch(uthread_context *from, const uthread_context *to);
void uthread_capture_fp(uthread_context *context);
void uthread_bootstrap(void);

#endif
#endif
