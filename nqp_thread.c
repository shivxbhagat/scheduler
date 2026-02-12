/*
References:

1. https://universityofmanitoba.desire2learn.com/d2l/le/608621/discussions/topics/239091/View
2. http://pages.cs.wisc.edu/~remzi/OSTEP/cpu-sched.pdf
3. http://pages.cs.wisc.edu/~remzi/OSTEP/cpu-sched-mlfq.pdf
4. http://pages.cs.wisc.edu/~remzi/OSTEP/threads-api.pdf
*/

#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#include <assert.h>
#include <signal.h>

#include "nqp_thread.h"
#include "nqp_thread_sched.h"

#include "def.h"

// Define the stack size for each thread.
#define STACK_SIZE SIGSTKSZ

// global variables
extern nqp_thread_t *thread_list;
extern nqp_thread_t *current_thread;
extern int num_threads;

static void thread_wrapper(void);

nqp_thread_t *nqp_thread_create(void (*task)(void *), void *arg)
{
    assert(task != NULL);
    nqp_thread_t *new_thread = malloc(sizeof(nqp_thread_t));

    if (new_thread != NULL)
    {

        // initialize the thread control block
        new_thread->start_routine = task;
        new_thread->arg = arg;
        new_thread->status = THREAD_READY;
        new_thread->stack = malloc(STACK_SIZE);
        new_thread->is_main = 0; // not the main thread
        new_thread->priority = 0;
        new_thread->last_start.tv_sec = 0;
        new_thread->last_start.tv_nsec = 0;
        new_thread->acc_runtime = 0;

        if ((new_thread->stack) != NULL && (getcontext(&new_thread->context) != -1))
        {
            new_thread->context.uc_stack.ss_sp = new_thread->stack;
            new_thread->context.uc_stack.ss_size = STACK_SIZE;
            new_thread->context.uc_link = NULL;
            makecontext(&new_thread->context, thread_wrapper, 0);

            // // insert the new thread into the circular list
            if (thread_list == NULL)
            {
                thread_list = new_thread;
                new_thread->next = new_thread; // point to itself
                current_thread = new_thread;
            }
            else
            {

                nqp_thread_t *last_thread = thread_list;
                while (last_thread->next != thread_list)
                {
                    last_thread = last_thread->next;
                }
                last_thread->next = new_thread;
                new_thread->next = thread_list;
            }

            // increment the number of threads
            num_threads++;
        }
        else
        {
            free(new_thread);
            new_thread = NULL;
        }
    }

    return new_thread;
}

// doubt, do i have to yield here?
int nqp_thread_join(nqp_thread_t *thread)
{
    int result = -1;
    assert(thread != NULL);

    if (thread != NULL)
    {
        while (thread->status != THREAD_FINISHED)
        {
            nqp_yield();
        }
        result = 0;
    }

    return result;
}

// thread_wrapper for the running the thread routine.
static void thread_wrapper(void)
{
    // Mark the thread as running.
    current_thread->status = THREAD_RUNNING;

    // Run the user-specified function.
    current_thread->start_routine(current_thread->arg);

    // When the function returns, exit the thread.
    nqp_exit();
}
