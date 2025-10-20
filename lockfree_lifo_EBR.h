/* Implementing Lock-free LIFO stack with push and pop operations. */

#include <stdbool.h>
#include <stdlib.h>
#include <stdatomic.h>
#include "smr.h"

typedef struct ebr_node {
    int val;
    struct ebr_node *next;
} ebr_node;

typedef struct ebr_stack {
    _Atomic(ebr_node *) top; //C11 atomics
} ebr_stack;

static ebr_stack *ebr_lifo_create() {
    ebr_stack *st = (ebr_stack *)malloc(sizeof(ebr_stack));
    if (st==NULL) return NULL;

    atomic_store(&st->top, NULL);

    return st;
}

static void ebr_lifo_destroy(ebr_stack *st) {
    if (st==NULL) return;

    ebr_node *node = atomic_load(&st->top);
    while (node!=NULL) {
        ebr_node *nxt = node->next;
        free(node);
        node = nxt;
    }
    free(st);
}

// Push operation for lock-free LIFO stack
static bool ebr_lifo_push(ebr_stack *st, int val) {
    ebr_node *node = (ebr_node *)malloc(sizeof(ebr_node));
    if (node==NULL) return false;
    node->val = val;

    ebr_node *top0;
    do {
        top0   = atomic_load(&st->top);
        node->next = top0;
    } while (!atomic_compare_exchange_strong(&st->top, &top0, node)); // CAS

    return true;
}

// Pop operation for lock-free LIFO stack
static bool ebr_lifo_pop(ebr_stack *st, int *val) {
    bool flag = false;
    smr_start_op();

    ebr_node *top0;
    ebr_node *next;

    while (1) {
        top0 = atomic_load(&st->top);
        if (top0 == NULL) { 
            flag = false; 
            break; 
        }
        next = top0->next;

        if (atomic_compare_exchange_strong(&st->top, &top0, next)) { // CAS
            if(val) *val = top0->val;
            smr_retire(top0);
            flag = true;
            break;
        }
    }
    smr_end_op();
    return flag;
}

