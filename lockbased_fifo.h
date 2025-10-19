/* Implementing Lock-based FIFO queue with thread-safe 
 * enqueue and dequeue operations */
#include <stdbool.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct fifo_node {
    int val;
    struct fifo_node *next;
} fifo_node;

typedef struct queue {
    pthread_mutex_t lock;
    fifo_node *head; // Initially points to sentinel node
    fifo_node *tail;
} fifo_queue;

static fifo_queue *fifo_create() {
    fifo_queue *q = (fifo_queue *)malloc(sizeof(fifo_queue));
    if (q==NULL) return NULL;

    if (pthread_mutex_init(&q->lock, NULL) != 0) { 
        free(q); 
        return NULL; 
    }

    fifo_node *node = (fifo_node *)malloc(sizeof(fifo_node));
    if (node == NULL) { 
        pthread_mutex_destroy(&q->lock); 
        free(q); 
        return NULL;
    }

    node->next = NULL;
    q->head = node;
    q->tail = node;

    return q;
}

static void fifo_destroy(fifo_queue *q) {
    if (q==NULL) return;

    pthread_mutex_lock(&q->lock);
    fifo_node *curr = q->head;
    q->head = NULL;
    q->tail = NULL;
    pthread_mutex_unlock(&q->lock);

    while (curr!=NULL) {
        fifo_node *nxt = curr->next;
        free(curr);
        curr = nxt;
    }
    pthread_mutex_destroy(&q->lock);
    free(q);
}

// Enqueue operation for FIFO Queue(Lock-based)
static bool fifo_enqueue(fifo_queue *q, int val) {
    fifo_node *node = (fifo_node *)malloc(sizeof(fifo_node));

    if (node == NULL) return false;
    node->val = val;
    node->next  = NULL;

    pthread_mutex_lock(&q->lock);
    q->tail->next = node;
    q->tail = node;
    pthread_mutex_unlock(&q->lock);

    return true;
}

// Dequeue operation for FIFO Queue(Lock-based)
static bool fifo_dequeue(fifo_queue *q, int *val) {
    bool flag  = false;
    fifo_node *front = NULL;

    pthread_mutex_lock(&q->lock);
    front = q->head->next;
    if (front!=NULL) {
        *val = front->val;
        q->head->next = front->next;

        if (q->tail == front) q->tail = q->head; // If only one element in the queue
        flag = true;
    }
    pthread_mutex_unlock(&q->lock);

    if (flag==true) free(front);
    return flag;
}
