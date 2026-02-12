/*
References:

1. https://universityofmanitoba.desire2learn.com/d2l/le/608621/discussions/topics/239091/View
2. http://pages.cs.wisc.edu/~remzi/OSTEP/cpu-sched.pdf
3. http://pages.cs.wisc.edu/~remzi/OSTEP/cpu-sched-mlfq.pdf
*/

#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#include <stdbool.h>
#include <assert.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include "nqp_thread.h"
#include "nqp_thread_sched.h"
#include "def.h"
#include <sys/queue.h>

extern nqp_thread_t *thread_list;
extern nqp_thread_t *current_thread;
extern int num_threads;

static nqp_scheduling_policy system_policy = NQP_SP_TWOTHREADS;
static nqp_sp_settings *mlfq_settings = NULL;
static ucontext_t main_context;

#define MAX_QUEUES 3
static nqp_thread_t *mlfq_queues[MAX_QUEUES] = {NULL};
static nqp_thread_t *mlfq_tails[MAX_QUEUES] = {NULL};
static struct timespec last_boost;

static bool all_threads_finished(void);
static bool all_threads_finished_mlfq(void);
static void enqueue_to(int level, nqp_thread_t *thread);
static nqp_thread_t *dequeue_from(int level);
static void boost_all_threads(void);

/*
 * all_threads_finished
 *
 * Returns true if all threads have finished executing.
 * For MLFQ, delegates to all_threads_finished_mlfq.
 */
static bool all_threads_finished(void)
{
    bool finished = true;
    if (system_policy == NQP_SP_MLFQ)
    {
        finished = all_threads_finished_mlfq();
    }
    else if (thread_list != NULL) // For FIFO and RR
    {
        nqp_thread_t *temp = thread_list;
        for (int i = 0; i < num_threads; i++)
        {
            if (temp->status != THREAD_FINISHED)
            {
                finished = false;
                break;
            }
            temp = temp->next;
        }
    }
    return finished;
}

/*
 * all_threads_finished_mlfq
 *
 * Checks each queue and returns true only if every thread in every queue
 * has finished executing.
 */
static bool all_threads_finished_mlfq(void)
{
    bool finished = true;
    for (int i = 0; i < MAX_QUEUES; i++)
    {
        nqp_thread_t *t = mlfq_queues[i];
        while (t)
        {
            if (t->status != THREAD_FINISHED)
            {
                finished = false;
                break;
            }
            t = t->next;
        }
        if (!finished)
        {
            break;
        }
    }
    return finished;
}

/*
 * enqueue_to
 *
 * Adds a thread to the specified MLFQ level.
 */
static void enqueue_to(int level, nqp_thread_t *thread)
{
    thread->next = NULL;
    if (!mlfq_queues[level])
    {
        mlfq_queues[level] = thread;
        mlfq_tails[level] = thread;
    }
    else
    {
        mlfq_tails[level]->next = thread;
        mlfq_tails[level] = thread;
    }
}

/*
 * dequeue_from
 *
 * Removes and returns the thread at the front of the specified queue.
 * If the queue is empty, returns NULL.
 */
static nqp_thread_t *dequeue_from(int level)
{
    nqp_thread_t *thread = mlfq_queues[level];
    if (thread)
    {
        mlfq_queues[level] = thread->next;
        if (!mlfq_queues[level])
            mlfq_tails[level] = NULL;
        thread->next = NULL;
    }
    return thread;
}

/*
 * boost_all_threads
 *
 * For every queue except the highest, removes all threads that are not finished,
 * resets their priority and accumulated runtime, and enqueues them into the highest queue.
 */
static void boost_all_threads(void)
{
    for (int i = 1; i < mlfq_settings->mlfq_settings.queues; i++)
    {
        while (mlfq_queues[i])
        {
            nqp_thread_t *t = dequeue_from(i);
            if (t && t->status != THREAD_FINISHED)
            {
                t->priority = 0;
                t->acc_runtime = 0;
                enqueue_to(0, t);
            }
        }
    }
}

/*
 * nqp_sched_init
 *
 * Initializes the scheduler for the given scheduling policy.
 * For MLFQ, copies the provided settings and ensures that the queue count is valid.
 */
int nqp_sched_init(const nqp_scheduling_policy policy, const nqp_sp_settings *settings)
{
    int result = -1;
    if (policy >= NQP_SP_TWOTHREADS && policy < NQP_SP_POLICIES)
    {
        system_policy = policy;
        result = 0;
        if (policy == NQP_SP_MLFQ && settings != NULL)
        {
            if (mlfq_settings == NULL)
            {
                mlfq_settings = malloc(sizeof(nqp_sp_settings));
            }
            *mlfq_settings = *settings;
            if (mlfq_settings->mlfq_settings.queues <= 0)
            {
                mlfq_settings->mlfq_settings.queues = MAX_QUEUES;
            }
            clock_gettime(CLOCK_REALTIME, &last_boost);
        }
    }
    return result;
}

/*
 * nqp_sched_start
 *
 * Starts the scheduler based on the selected scheduling policy.
 * For MLFQ, initializes the queues and enters the main scheduling loop.
 */
void nqp_sched_start(void)
{
    getcontext(&main_context);

    if (thread_list != NULL)
    {
        if (system_policy == NQP_SP_TWOTHREADS)
        {
            current_thread = thread_list;
            setcontext(&current_thread->context);
        }
        else if (system_policy == NQP_SP_FIFO || system_policy == NQP_SP_RR)
        {
            if (current_thread->status == THREAD_READY)
            {
                swapcontext(&main_context, &current_thread->context);
            }
            while (!all_threads_finished())
            {
                nqp_yield();
            }
        }
        else if (system_policy == NQP_SP_MLFQ)
        {
            // Enqueue all threads into queue 0 and reset accumulated runtime.
            nqp_thread_t *t = thread_list;
            for (int i = 0; i < num_threads; i++)
            {
                nqp_thread_t *next = t->next;
                t->priority = 0;
                t->acc_runtime = 0;
                enqueue_to(0, t);
                t = next;
            }
            // Pick the first runnable thread.
            current_thread = NULL;
            while ((current_thread = dequeue_from(0)) != NULL)
            {
                if (current_thread->status != THREAD_FINISHED)
                    break;
            }
            if (current_thread)
            {
                clock_gettime(CLOCK_REALTIME, &current_thread->last_start);
                swapcontext(&main_context, &current_thread->context);
            }
            // Main scheduling loop.
            while (!all_threads_finished())
            {
                current_thread = NULL;
                for (int i = 0; i < mlfq_settings->mlfq_settings.queues; i++)
                {
                    while ((current_thread = dequeue_from(i)) != NULL)
                    {
                        if (current_thread->status != THREAD_FINISHED)
                            break;
                    }
                    if (current_thread != NULL)
                        break;
                }
                if (current_thread != NULL)
                {
                    clock_gettime(CLOCK_REALTIME, &current_thread->last_start);
                    swapcontext(&main_context, &current_thread->context);
                }
            }
        }
    }
}

/*
 * nqp_yield
 *
 * Causes the current thread to yield the processor.
 * Depending on the scheduling policy, the next thread is chosen accordingly.
 * For MLFQ, elapsed time is accumulated and used to determine demotion.
 */
void nqp_yield(void)
{
    if (system_policy == NQP_SP_FIFO)
    {
        if (current_thread->status == THREAD_FINISHED)
        {
            nqp_thread_t *prev = current_thread;
            nqp_thread_t *next = current_thread->next;
            while (next != current_thread && next->status == THREAD_FINISHED)
            {
                next = next->next;
            }
            if (!(next == current_thread && current_thread->status == THREAD_FINISHED))
            {
                current_thread = next;
                swapcontext(&prev->context, &current_thread->context);
            }
        }
    }
    else if (system_policy == NQP_SP_RR)
    {
        nqp_thread_t *prev = current_thread;
        nqp_thread_t *next = current_thread->next;
        while (next != current_thread && next->status == THREAD_FINISHED)
        {
            next = next->next;
        }
        if (!(next == current_thread && current_thread->status == THREAD_FINISHED))
        {
            current_thread = next;
            swapcontext(&prev->context, &current_thread->context);
        }
    }
    else if (system_policy == NQP_SP_MLFQ && current_thread != NULL)
    {
        // Accumulate elapsed time and check for demotion.
        struct timespec now;
        clock_gettime(CLOCK_REALTIME, &now);

        // Calculate elapsed time since last start.
        long elapsed = (now.tv_sec - current_thread->last_start.tv_sec) * 1000000 +
                       (now.tv_nsec - current_thread->last_start.tv_nsec) / 1000;

        // Update the last start time.
        long total_runtime = current_thread->acc_runtime + elapsed;

        // Check if the thread should be demoted.
        if (total_runtime >= mlfq_settings->mlfq_settings.queue_time_allotment &&
            current_thread->priority < mlfq_settings->mlfq_settings.queues - 1)
        {
            current_thread->priority++;
            current_thread->acc_runtime = 0;
        }
        else
        {
            current_thread->acc_runtime = total_runtime;
        }

        // Requeue the current thread.
        if (current_thread->status != THREAD_FINISHED)
        {
            enqueue_to(current_thread->priority, current_thread);
        }

        // Check if the boost time has elapsed.
        struct timespec boost_now;
        clock_gettime(CLOCK_REALTIME, &boost_now);

        // Calculate elapsed time since last boost.
        long boost_elapsed = (boost_now.tv_sec - last_boost.tv_sec) * 1000000 +
                             (boost_now.tv_nsec - last_boost.tv_nsec) / 1000;

        // If the boost time has elapsed, boost all threads.
        if (boost_elapsed >= mlfq_settings->mlfq_settings.boost_time)
        {
            boost_all_threads();
            clock_gettime(CLOCK_REALTIME, &last_boost);
        }

        nqp_thread_t *prev = current_thread;
        current_thread = NULL;

        // Find the next runnable thread.
        for (int i = 0; i < mlfq_settings->mlfq_settings.queues; i++)
        {
            while ((current_thread = dequeue_from(i)) != NULL)
            {
                if (current_thread->status != THREAD_FINISHED)
                    break;
            }
            if (current_thread != NULL)
                break;
        }

        // If a runnable thread is found, switch to it.
        // Otherwise, check if all threads are finished, main context will be automatically
        // switched to by nqp_exit.
        if (current_thread != NULL)
        {
            clock_gettime(CLOCK_REALTIME, &current_thread->last_start);
            swapcontext(&prev->context, &current_thread->context);
        }
    }
}

/*
 * nqp_exit
 *
 * Marks the current thread as finished and yields the processor.
 * If all threads have finished, switches back to the main context.
 */
void nqp_exit(void)
{
    if (current_thread != NULL)
    {
        current_thread->status = THREAD_FINISHED;
        if (all_threads_finished())
        {
            setcontext(&main_context);
        }
        nqp_yield();
    }
}
