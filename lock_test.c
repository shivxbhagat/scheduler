

/*
 *
 * This file demonstrates concurrent insertion into a shared linked list with
 * and without proper locking. Two tests are provided:
 *
 * 1. With Lock:
 *    - Uses the custom spinlock mutex (from nqp_thread_locks) to protect
 *      the critical section during node insertion.
 *    - The final node count should match the expected total.
 *
 * 2. Without Lock:
 *    - Intentionally omits any synchronization, demonstrating the issues
 *      (e.g., data races or lost updates) that can occur in a concurrent environment.
 *
 * Reference: https://code.cs.umanitoba.ca/comp3430-winter2025/thread-management/-/tree/main/critical-sections?ref_type=heads
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "nqp_thread_locks.h"

// Define the Node structure.
typedef struct Node
{
    int value;
    struct Node *next;
} Node;

/* ---------------------------
   Test 1: With Lock
   ---------------------------
   Global variables for the test with locking.
*/

Node *locked_head = NULL;
nqp_mutex_t *list_mutex = NULL;

// insert_node_with_lock: Inserts a new node into the list with proper locking.
void insert_node_with_lock(int value)
{
    nqp_thread_mutex_lock(list_mutex);

    Node *new_node = malloc(sizeof(Node));
    if (new_node == NULL)
    {
        fprintf(stderr, "Failed to allocate new node\n");
        nqp_thread_mutex_unlock(list_mutex);
        return;
    }
    new_node->value = value;
    new_node->next = locked_head;
    locked_head = new_node;

    nqp_thread_mutex_unlock(list_mutex);
}

#define NUM_INSERTS 1000

// Thread function for inserting nodes with locking.
void *thread_func_with_lock(void *arg)
{
    int thread_id = *(int *)arg;
    for (int i = 0; i < NUM_INSERTS; i++)
    {
        insert_node_with_lock(thread_id * NUM_INSERTS + i);
    }
    return NULL;
}

/* ---------------------------
   Test 2: Without Lock
   ---------------------------
   Global variables for the test without locking.
*/
Node *unlocked_head = NULL; // Head pointer for the unlocked list.

// insert_node_without_lock: Inserts a new node into the list without any synchronization.
void insert_node_without_lock(int value)
{
    Node *new_node = malloc(sizeof(Node));
    if (new_node != NULL)
    {
        new_node->value = value;
        new_node->next = unlocked_head;
        unlocked_head = new_node;
    }
}

// Thread function for inserting nodes without locking.
void *thread_func_without_lock(void *arg)
{
    int thread_id = *(int *)arg;
    for (int i = 0; i < NUM_INSERTS; i++)
    {
        insert_node_without_lock(thread_id * NUM_INSERTS + i);
    }
    return NULL;
}

// Helper function to free a linked list.
void free_list(Node *head)
{
    Node *current = head;
    while (current != NULL)
    {
        Node *temp = current;
        current = current->next;
        free(temp);
    }
}

// Test with locking: Create threads to insert nodes and count the final node count.
void test_with_lock(void)
{
    const int NUM_THREADS = 4;
    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    // Initialize the list and mutex.
    locked_head = NULL;
    list_mutex = nqp_thread_mutex_init();

    // Create threads to perform locked insertions.
    for (int i = 0; i < NUM_THREADS; i++)
    {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, thread_func_with_lock, &thread_ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(threads[i], NULL);
    }

    // Count nodes in the locked list.
    int count = 0;
    Node *curr = locked_head;
    while (curr != NULL)
    {
        count++;
        curr = curr->next;
    }
    int expected = NUM_THREADS * NUM_INSERTS;
    printf("With Lock: Total nodes inserted = %d (expected = %d)\n", count, expected);

    // Clean up.
    free_list(locked_head);
    nqp_thread_mutex_destroy(list_mutex);
}

// Test without locking: Create threads to insert nodes without synchronization.
void test_without_lock(void)
{
    const int NUM_THREADS = 4;
    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    // Initialize the unlocked list.
    unlocked_head = NULL;

    // Create threads to perform insertions without locking.
    for (int i = 0; i < NUM_THREADS; i++)
    {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, thread_func_without_lock, &thread_ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(threads[i], NULL);
    }

    // Count nodes in the unlocked list.
    int count = 0;
    Node *curr = unlocked_head;
    while (curr != NULL)
    {
        count++;
        curr = curr->next;
    }
    int expected = NUM_THREADS * NUM_INSERTS;
    printf("Without Lock: Total nodes inserted = %d (expected = %d)\n", count, expected);

    // Clean up.
    free_list(unlocked_head);
}

int main(void)
{
    printf("Testing critical section with proper locking:\n");
    test_with_lock();
    printf("\n");

    printf("Testing critical section without locking (data races expected):\n");
    test_without_lock();
    printf("\n");

    return EXIT_SUCCESS;
}
