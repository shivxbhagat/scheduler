// nqp_thread_defs.h
#pragma once

#include <ucontext.h>
#include <time.h>

// Thread status enum
typedef enum
{
    THREAD_READY,
    THREAD_RUNNING,
    THREAD_FINISHED
} thread_status_t;

// Thread Control Block (TCB)
typedef struct NQP_THREAD_T
{
    ucontext_t context;
    void (*start_routine)(void *);
    void *arg;
    thread_status_t status;
    void *stack;
    struct NQP_THREAD_T *next;
    int is_main;
    int priority;
    struct timespec last_start;
    long acc_runtime;
} nqp_thread_t;

// External global variables
extern nqp_thread_t *current_thread;
extern nqp_thread_t *thread_list;
extern int num_threads;
