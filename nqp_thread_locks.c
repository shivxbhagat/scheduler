/*
References:

1. https://universityofmanitoba.desire2learn.com/d2l/le/608621/discussions/topics/239091/View
*/

#include <stdatomic.h>
#include <stdlib.h>
#include <sched.h>
#include "nqp_thread_locks.h"
#include "nqp_thread_sched.h"

#define SPIN_THRESHOLD 100000

// mutex structure using an atomic flag for the spinlock.
struct NQP_THREAD_MUTEX_T
{
    atomic_flag locked;
};

nqp_mutex_t *nqp_thread_mutex_init(void)
{
    nqp_mutex_t *mutex = malloc(sizeof(nqp_mutex_t));
    if (mutex != NULL)
    {
        atomic_flag_clear(&mutex->locked);
    }
    return mutex;
}

int nqp_thread_mutex_lock(nqp_mutex_t *mutex)
{
    int result = -1;
    if (mutex != NULL)
    {
        int spin_count = 0;

        // Spin until we can acquire the lock or reach the spin threshold
        while (atomic_flag_test_and_set(&mutex->locked))
        {
            spin_count++;
            if (spin_count >= SPIN_THRESHOLD)
            {
                nqp_yield();
                spin_count = 0;
            }
        }

        // Successfully acquired the lock
        result = 0;
    }

    return result;
}

int nqp_thread_mutex_trylock(nqp_mutex_t *mutex)
{
    int result = -1;
    if (mutex != NULL)
    {

        // Try to acquire the lock without blocking
        if (atomic_flag_test_and_set(&mutex->locked))
        {
            result = 1; // Lock is already held by another thread
        }

        result = 0;
    }

    return result;
}

int nqp_thread_mutex_unlock(nqp_mutex_t *mutex)
{
    int result = -1;
    if (mutex != NULL)
    {
        // Release the lock
        atomic_flag_clear(&mutex->locked);

        result = 0;
    }

    return result;
}

int nqp_thread_mutex_destroy(nqp_mutex_t *mutex)
{
    int result = -1;
    if (mutex != NULL)
    {
        free(mutex);
        result = 0;
    }

    return result;
}
