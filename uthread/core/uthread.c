#ifndef _WIN64
#error This library requires 64-bit Windows.
#endif

#include "uthread.h"
#include "uthread_context.h"

#include <windows.h>
#include <stdlib.h>

enum { STACK_BYTES = 256 * 1024, INITIAL_STACK_BYTES = 48 };

_Static_assert(offsetof(NT_TIB, StackBase) == TIB_STACK_BASE, "TIB stack base");
_Static_assert(offsetof(NT_TIB, StackLimit) == TIB_STACK_LIMIT, "TIB stack limit");

struct uthread {
    uthread_context context;      // 寄存器现场
    uthread_scheduler *scheduler; // 所属调度器
    uthread_entry entry;          // 入口函数
    void *arg;                    // 入口参数
    void *stack_allocation;       // VirtualAlloc 基址
    uthread_state state;          // 状态
    uthread *ready_prev;          // 就绪队列前驱
    uthread *ready_next;          // 就绪队列后继
    uthread *all_next;            // 所有线程单链表
    uthread *waiting_for;         // 在等哪个线程
};

struct uthread_scheduler {
    uthread_context context;  // 调度器自己的现场
    size_t page_size;         // 系统页大小
    uthread *ready_head;      // 就绪队列头
    uthread *ready_tail;      // 就绪队列尾
    uthread *threads;         // 所有线程链表头
    uthread *current;         // 当前正在跑的线程
};

static uthread_scheduler *active_scheduler;

/*
    把 thread 挂到就绪队列尾部，状态设为 READY
*/
static void enqueue(uthread_scheduler *scheduler, uthread *thread)
{
    thread->state = UTHREAD_READY;
    thread->ready_prev = scheduler->ready_tail;
    thread->ready_next = NULL;
    if (scheduler->ready_tail != NULL) 
    {
        scheduler->ready_tail->ready_next = thread;
    } 
    else 
    {
        scheduler->ready_head = thread;
    }
    scheduler->ready_tail = thread;
}

/*
    从就绪队列摘除
*/
static void remove_ready(uthread_scheduler *scheduler, uthread *thread)
{
    if (thread->ready_prev != NULL) 
    {
        thread->ready_prev->ready_next = thread->ready_next;
    } 
    else 
    {
        scheduler->ready_head = thread->ready_next;
    }
    if (thread->ready_next != NULL) 
    {
        thread->ready_next->ready_prev = thread->ready_prev;
    } 
    else 
    {
        scheduler->ready_tail = thread->ready_prev;
    }
    thread->ready_prev = NULL;
    thread->ready_next = NULL;
}

/*
    释放协程的栈内存（VirtualAlloc 分配的那一整块）。如果已经释放过（指针为 NULL），什么都不做
*/
static void release_stack(uthread *thread)
{
    if (thread->stack_allocation != NULL) 
    {
        VirtualFree(thread->stack_allocation, 0, MEM_RELEASE);
        thread->stack_allocation = NULL;
    }
}

/*
    把 thread 标记为结束状态（FINISHED 或 CANCELLED），并唤醒所有正在等它的线程
*/
static void complete(uthread *thread, uthread_state state)
{
    uthread_scheduler *scheduler = thread->scheduler;
    thread->state = state;
    thread->waiting_for = NULL;
    for (uthread *waiter = scheduler->threads; waiter != NULL; waiter = waiter->all_next) {
        if (waiter->waiting_for == thread) 
        {
            waiter->waiting_for = NULL;
            enqueue(scheduler, waiter);
        }
    }
}

/*
    线程的 C 入口。由 uthread_bootstrap 通过 call 进来
*/
_Noreturn void uthread_start(uthread *thread)
{
    thread->entry(thread->arg);
    complete(thread, UTHREAD_FINISHED);
    uthread_switch(&thread->context, &thread->scheduler->context);
    abort();
}

/*
    分配并初始化一个调度器。
*/
uthread_scheduler *uthread_scheduler_create(void)
{
    uthread_scheduler *scheduler = calloc(1, sizeof(*scheduler));
    if (scheduler != NULL) 
    {
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        scheduler->page_size = info.dwPageSize;
    }
    return scheduler;
}

/*
    销毁调度器，释放所有线程的栈和结构体，再释放调度器本身
*/
uthread_result uthread_scheduler_destroy(uthread_scheduler *scheduler)
{
    if (scheduler == NULL || active_scheduler == scheduler) {
        return UTHREAD_INVALID_OPERATION;
    }
    uthread *thread = scheduler->threads;
    while (thread != NULL) {
        uthread *next = thread->all_next;
        release_stack(thread);
        free(thread);
        thread = next;
    }
    free(scheduler);
    return UTHREAD_OK;
}

uthread *uthread_create(uthread_scheduler *scheduler, uthread_entry entry, void *arg)
{
    if (scheduler == NULL || entry == NULL) 
    {
        return NULL;
    }
    uthread *thread = calloc(1, sizeof(uthread));
    if (thread == NULL) {
        return NULL;
    }

    unsigned char *region = VirtualAlloc(NULL, STACK_BYTES + scheduler->page_size,MEM_RESERVE, PAGE_NOACCESS);
    if (region == NULL) {
        free(thread);
        return NULL;
    }
    thread->stack_allocation = region;
    unsigned char *stack_limit = region + scheduler->page_size;
    if (VirtualAlloc(stack_limit, STACK_BYTES, MEM_COMMIT, PAGE_READWRITE) == NULL) {
        release_stack(thread);
        free(thread);
        return NULL;
    }
    unsigned char *stack_base = stack_limit + STACK_BYTES;
    thread->context.stack_base = stack_base;
    thread->context.stack_limit = stack_limit;
    thread->context.rsp = (uintptr_t)(stack_base - INITIAL_STACK_BYTES);
    thread->context.rip = (uintptr_t)uthread_bootstrap;
    thread->context.r12 = (uintptr_t)thread;
    uthread_capture_fp(&thread->context);

    thread->scheduler = scheduler;
    thread->entry = entry;
    thread->arg = arg;
    thread->all_next = scheduler->threads;
    scheduler->threads = thread;
    enqueue(scheduler, thread);
    return thread;
}

/*
    整个库的调度循环
*/
uthread_result uthread_run(uthread_scheduler *scheduler)
{
    if (scheduler == NULL || active_scheduler != NULL) 
    {
        return UTHREAD_INVALID_OPERATION;
    }

    active_scheduler = scheduler;
    while (scheduler->ready_head != NULL) 
    {
        uthread *thread = scheduler->ready_head;
        remove_ready(scheduler, thread);
        scheduler->current = thread;
        thread->state = UTHREAD_RUNNING;
        uthread_switch(&scheduler->context, &thread->context);
        scheduler->current = NULL;
        if (thread->state == UTHREAD_FINISHED) 
        {
            release_stack(thread);
        }
    }
    active_scheduler = NULL;
    return UTHREAD_OK;
}

/*
    当前协程主动让出 CPU，把自己放回就绪队列尾部，切回调度器
*/
uthread_result uthread_yield(uthread_scheduler *scheduler)
{
    if (scheduler == NULL || active_scheduler != scheduler) {
        return UTHREAD_INVALID_OPERATION;
    }

    uthread *thread = scheduler->current;
    enqueue(scheduler, thread);
    uthread_switch(&thread->context, &scheduler->context);
    return UTHREAD_OK;
}

uthread_result uthread_cancel(uthread *thread)
{
    if (thread == NULL) {
        return UTHREAD_INVALID_OPERATION;
    }
    if (thread->state == UTHREAD_READY) {
        remove_ready(thread->scheduler, thread);
    } else if (thread->state != UTHREAD_WAITING) {
        return UTHREAD_INVALID_OPERATION;
    }

    complete(thread, UTHREAD_CANCELLED);
    release_stack(thread);
    return UTHREAD_OK;
}

/*
    当前协程等待 thread 结束。若 thread 已结束则立即返回；否则挂起自己，等 complete 唤醒
*/
uthread_result uthread_join(uthread *thread)
{
    if (thread == NULL || active_scheduler == NULL || active_scheduler != thread->scheduler) {
        return UTHREAD_INVALID_OPERATION;
    }

    uthread_scheduler *scheduler = active_scheduler;
    uthread *current = scheduler->current;

    /*
        死锁检测循环
    */
    for (uthread *target = thread; target != NULL; target = target->waiting_for) 
    {
        if (target == current) {
            return UTHREAD_JOIN_CYCLE;
        }
    }

    if (thread->state != UTHREAD_FINISHED && thread->state != UTHREAD_CANCELLED) {
        current->waiting_for = thread;
        current->state = UTHREAD_WAITING;
        uthread_switch(&current->context, &scheduler->context);
    }
    if (thread->state == UTHREAD_CANCELLED) 
    {
        return UTHREAD_JOIN_CANCELLED;
    }
    return UTHREAD_OK;
}

/*
    返回线程当前状态。传入 NULL 时返回 UTHREAD_STATE_INVALID
*/
uthread_state uthread_get_state(const uthread *thread)
{
    if (thread == NULL)
    {
        return UTHREAD_STATE_INVALID;
    }
    return thread->state;
}
