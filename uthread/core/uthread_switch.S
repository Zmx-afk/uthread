#include "uthread_context.h"

.intel_syntax noprefix
.text

.globl uthread_switch
.def uthread_switch; .scl 2; .type 32; .endef
uthread_switch:
    mov [rcx + CTX_RSP], rsp
    mov rax, [rsp]
    mov [rcx + CTX_RIP], rax
    
    mov [rcx + CTX_RBX], rbx
    mov [rcx + CTX_RBP], rbp
    mov [rcx + CTX_RDI], rdi
    mov [rcx + CTX_RSI], rsi
    mov [rcx + CTX_R12], r12
    mov [rcx + CTX_R13], r13
    mov [rcx + CTX_R14], r14
    mov [rcx + CTX_R15], r15
    stmxcsr [rcx + CTX_MXCSR]
    fnstcw [rcx + CTX_X87CW]
    movdqu [rcx + CTX_XMM + 0*16], xmm6
    movdqu [rcx + CTX_XMM + 1*16], xmm7
    movdqu [rcx + CTX_XMM + 2*16], xmm8
    movdqu [rcx + CTX_XMM + 3*16], xmm9
    movdqu [rcx + CTX_XMM + 4*16], xmm10
    movdqu [rcx + CTX_XMM + 5*16], xmm11
    movdqu [rcx + CTX_XMM + 6*16], xmm12
    movdqu [rcx + CTX_XMM + 7*16], xmm13
    movdqu [rcx + CTX_XMM + 8*16], xmm14
    movdqu [rcx + CTX_XMM + 9*16], xmm15
    mov rax, gs:[TIB_STACK_BASE]
    mov [rcx + CTX_STACK_BASE], rax
    mov rax, gs:[TIB_STACK_LIMIT]
    mov [rcx + CTX_STACK_LIMIT], rax

    mov rbx, [rdx + CTX_RBX]
    mov rbp, [rdx + CTX_RBP]
    mov rdi, [rdx + CTX_RDI]
    mov rsi, [rdx + CTX_RSI]
    mov r12, [rdx + CTX_R12]
    mov r13, [rdx + CTX_R13]
    mov r14, [rdx + CTX_R14]
    mov r15, [rdx + CTX_R15]
    ldmxcsr [rdx + CTX_MXCSR]
    fldcw [rdx + CTX_X87CW]
    movdqu xmm6, [rdx + CTX_XMM + 0*16]
    movdqu xmm7, [rdx + CTX_XMM + 1*16]
    movdqu xmm8, [rdx + CTX_XMM + 2*16]
    movdqu xmm9, [rdx + CTX_XMM + 3*16]
    movdqu xmm10, [rdx + CTX_XMM + 4*16]
    movdqu xmm11, [rdx + CTX_XMM + 5*16]
    movdqu xmm12, [rdx + CTX_XMM + 6*16]
    movdqu xmm13, [rdx + CTX_XMM + 7*16]
    movdqu xmm14, [rdx + CTX_XMM + 8*16]
    movdqu xmm15, [rdx + CTX_XMM + 9*16]
    mov rax, [rdx + CTX_STACK_BASE]
    mov gs:[TIB_STACK_BASE], rax
    mov rax, [rdx + CTX_STACK_LIMIT]
    mov gs:[TIB_STACK_LIMIT], rax

    mov rsp, [rdx + CTX_RSP]
    mov rax, [rdx + CTX_RIP]
    mov [rsp], rax
    ret

.globl uthread_capture_fp
.def uthread_capture_fp; .scl 2; .type 32; .endef
uthread_capture_fp:
    stmxcsr [rcx + CTX_MXCSR]
    fnstcw [rcx + CTX_X87CW]
    ret

.globl uthread_bootstrap
.def uthread_bootstrap; .scl 2; .type 32; .endef
.seh_proc uthread_bootstrap
uthread_bootstrap:
    sub rsp, 40
    .seh_stackalloc 40
    .seh_endprologue
    mov rcx, r12
    call uthread_start
    ud2
.seh_endproc
