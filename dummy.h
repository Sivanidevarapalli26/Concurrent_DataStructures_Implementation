// dummy queue (no-op queue)

#include <stdbool.h>
#include <stdlib.h>

/* The node object (i.e., a node in the list) */
typedef struct dummy_node {
    struct dummy_node *next;
} dummy_node;

/* The queue object (contains global data for the queue, e.g., head and tail) */
typedef struct dummy_queue {
    dummy_node *head;
    dummy_node *tail;
} dummy_queue;

static dummy_queue *dummy_create()  {
    return calloc(1, sizeof(dummy_queue));
}

static bool dummy_enqueue(dummy_queue *object, int val) {
    /* You can access object->head, object->tail, allocate dummy_node and insert
       it to the queue as necessary. */

    /* Inserts 'val' and returns 'true' if successful. */
    return true;
} 

static bool dummy_dequeue(dummy_queue *object, int *val_ptr) {
    /* Retrieves a value to *val_ptr and returns 'true' if successful,
       otherwise (if the queue is empty), returns 'false'. */
    *val_ptr = 0;
    return true;
}
