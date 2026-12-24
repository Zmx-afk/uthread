#include "uthread.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    uthread_scheduler *scheduler;
    uthread *first;
    uthread *second;
    uthread *third;
} demo_threads;

static void check(int condition, const char *operation)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", operation);
        exit(EXIT_FAILURE);
    }
}

static void first_thread(void *arg)
{
    demo_threads *demo = arg;
    check(uthread_get_state(demo->first) == UTHREAD_RUNNING, "A is running");
    int count = 1;
    printf("A count=%d, yield\n", count);
    check(uthread_yield(demo->scheduler) == UTHREAD_OK, "A yields");
    printf("A count=%d, wait for B\n", ++count);
    check(uthread_join(demo->second) == UTHREAD_OK, "A joins B");
    check(uthread_get_state(demo->second) == UTHREAD_FINISHED, "B finished");
    check(uthread_get_state(demo->third) == UTHREAD_CANCELLED, "C cancelled");
    printf("A count=%d, woke after B finished\n", ++count);
}

static void second_thread(void *arg)
{
    demo_threads *demo = arg;
    int count = 1;
    printf("B count=%d, yield\n", count);
    check(uthread_yield(demo->scheduler) == UTHREAD_OK, "B yields");
    check(uthread_get_state(demo->first) == UTHREAD_WAITING, "A waits for B");
    check(uthread_get_state(demo->third) == UTHREAD_READY, "C is ready");
    check(uthread_cancel(demo->third) == UTHREAD_OK, "B cancels C");
    printf("B count=%d, cancelled C and now returning\n", ++count);
}

static void third_thread(void *arg)
{
    demo_threads *demo = arg;
    puts("C ran once, then yielded");
    uthread_yield(demo->scheduler);
    check(0, "C must never be resumed after cancellation");
}

int main(void)
{
    demo_threads demo = {0};
    demo.scheduler = uthread_scheduler_create();
    check(demo.scheduler != NULL, "create scheduler");
    demo.first = uthread_create(demo.scheduler, first_thread, &demo);
    demo.second = uthread_create(demo.scheduler, second_thread, &demo);
    demo.third = uthread_create(demo.scheduler, third_thread, &demo);
    check(uthread_get_state(demo.first) == UTHREAD_READY, "A created");
    check(uthread_get_state(demo.second) == UTHREAD_READY, "B created");
    check(uthread_get_state(demo.third) == UTHREAD_READY, "C created");
    puts("Created A, B, C in READY state");

    check(uthread_run(demo.scheduler) == UTHREAD_OK, "run scheduler");
    check(uthread_get_state(demo.first) == UTHREAD_FINISHED, "A finished");
    check(uthread_get_state(demo.second) == UTHREAD_FINISHED, "B finished");
    check(uthread_get_state(demo.third) == UTHREAD_CANCELLED, "C cancelled");
    check(uthread_scheduler_destroy(demo.scheduler) == UTHREAD_OK, "destroy scheduler");
    puts("PASS: A and B finished; C was cancelled");
    return EXIT_SUCCESS;
}
