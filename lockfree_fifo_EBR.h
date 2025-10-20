/* Implementing Lock-free FIFO Queue with both enqueue and
   dequeue operations. */

#include <stdbool.h>
#include <stdlib.h>
#include <stdatomic.h>
#include "smr.h"

typedef struct ebr_q_node {
    int val;
    _Atomic(struct ebr_q_node *) next;
} ebr_q_node;

typedef struct ebr_queue {
    _Atomic(ebr_q_node *) head;
    _Atomic(ebr_q_node *) tail;
} ebr_queue;

static ebr_queue *ebr_fifo_create() {
    ebr_q_node *sentinal = (ebr_q_node *)malloc(sizeof(ebr_q_node));

    if (sentinal==NULL) return NULL;

    atomic_store(&sentinal->next, NULL);

    ebr_queue *q = (ebr_queue *)malloc(sizeof(ebr_queue));

    if (q==NULL) { 
        free(sentinal); 
        return NULL; 
    }

    atomic_store(&q->head, sentinal);
    atomic_store(&q->tail, sentinal);

    return q;
}

static void ebr_fifo_destroy(ebr_queue *q) {
    if (q==NULL) return;

    ebr_q_node *node = atomic_load(&q->head);
    while (node != NULL) {
        ebr_q_node *nxt = atomic_load(&node->next);
        free(node);
        node = nxt;
    }

    free(q);
}

// Enqueue operation for lock-free FIFO queue
static bool ebr_fifo_enqueue(ebr_queue *q, int val) {

    ebr_q_node *node = (ebr_q_node *)malloc(sizeof(ebr_q_node));

    if (node==NULL) return false;
    node->val = val;

    atomic_store(&node->next, NULL);

    smr_start_op();

    while (1) {
        ebr_q_node *tail = atomic_load(&q->tail);
        ebr_q_node *next = atomic_load(&tail->next);

        if (next == NULL) {
            ebr_q_node *new = NULL;
            if (atomic_compare_exchange_strong(&tail->next, &new, node)) { //CAS mainly for checking
                atomic_compare_exchange_strong(&q->tail, &tail, node);  // CAS for moving tail to new node
                smr_end_op();
                return true;
            }
        } 
        else {
            atomic_compare_exchange_strong(&q->tail, &tail, next); // Help to tail for moving forward
        }
    }
}

// Dequeue operation for lock-free FIFO Queue
static bool ebr_fifo_dequeue(ebr_queue *q, int *val) {

    bool flag = false;

    smr_start_op();

    while (1) {
        ebr_q_node *head = atomic_load(&q->head);
        ebr_q_node *tail = atomic_load(&q->tail);
        ebr_q_node *next = atomic_load(&head->next);

        if (next == NULL) {
            flag = false;       // Queue -> empty
            break;
        }
        if (head == tail) {
            atomic_compare_exchange_strong(&q->tail, &tail, next); // CAS
            continue;
        }

        int value = next->val;
        if (atomic_compare_exchange_strong(&q->head, &head, next)) { // CAS
            if (val) *val = value;
            smr_retire(head); // retiring old sentinal and next becomes new sentinal.
            flag = true;
            break;
        }
    }
    smr_end_op();
    return flag;
}

