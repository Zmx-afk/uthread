#ifndef UTHREAD_H
#define UTHREAD_H

typedef struct uthread_scheduler uthread_scheduler;
typedef struct uthread uthread;
typedef void (*uthread_entry)(void *arg);

typedef enum {
    UTHREAD_STATE_INVALID,
    UTHREAD_READY,
    UTHREAD_RUNNING,
    UTHREAD_WAITING,
    UTHREAD_FINISHED,
    UTHREAD_CANCELLED
} uthread_state;

typedef enum {
    UTHREAD_OK,
    UTHREAD_INVALID_OPERATION,
    UTHREAD_JOIN_CYCLE,
    UTHREAD_JOIN_CANCELLED
} uthread_result;

uthread_scheduler *uthread_scheduler_create(void);
uthread_result uthread_scheduler_destroy(uthread_scheduler *scheduler);
uthread *uthread_create(uthread_scheduler *scheduler, uthread_entry entry, void *arg);
uthread_result uthread_run(uthread_scheduler *scheduler);
uthread_result uthread_yield(uthread_scheduler *scheduler);
uthread_result uthread_cancel(uthread *thread);
uthread_result uthread_join(uthread *thread);
uthread_state uthread_get_state(const uthread *thread);

#endif
