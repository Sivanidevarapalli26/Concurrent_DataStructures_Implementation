/* Implementing Lock-based LIFO stack using a single pthread    _mutex.
 * Thread-safe push/pop with heap-allocated nodes. */
#include <stdbool.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct node {  //LIFO stack node
    int val;
    struct node *next;
} lifo_node;

typedef struct stack {
    pthread_mutex_t lock;
    lifo_node *top;
} lifo_stack;

static lifo_stack *lifo_create() {
    lifo_stack *st = (lifo_stack *)malloc(sizeof(lifo_stack));
    if (st==NULL) return NULL;
    st->top = NULL; //Initially set top pointer to NULL.
    if (pthread_mutex_init(&st->lock, NULL) != 0) {
        free(st);
        return NULL;
    }
    return st;
}

static void lifo_destroy(lifo_stack *st) {
    if (st==NULL) return;
    // Removing leftover nodes under the lock and free the stack.
    pthread_mutex_lock(&st->lock);
    lifo_node *curr = st->top;
    st->top = NULL;
    pthread_mutex_unlock(&st->lock);

    while (curr) {
        lifo_node *nxt = curr->next;
        free(curr);
        curr = nxt;
    }
    pthread_mutex_destroy(&st->lock);
    free(st);
}

// Push operation in stack for lock-based.
static bool lifo_push(lifo_stack *st, int val) {
    lifo_node *node = (lifo_node *)malloc(sizeof(lifo_node));
    if (node==NULL) return false;
    node->val = val;
    pthread_mutex_lock(&st->lock);
    node->next = st->top;
    st->top = node;
    pthread_mutex_unlock(&st->lock);
    return true;
}

// Pop operation in stack for lock-based.
static bool lifo_pop(lifo_stack *st, int *value) {
    bool flag = false;
    pthread_mutex_lock(&st->lock);
    lifo_node *node = st->top;
    if (node!=NULL) {
        st->top = node->next;
        flag = true;
    }
    pthread_mutex_unlock(&st->lock);

    if (flag==true) {
        if (value!=NULL){
             *value = node->val;
        }
        free(node);
    }
    return flag;
}

