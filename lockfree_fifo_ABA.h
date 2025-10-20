/* Implementing Lock-free FIFO Queue with ABA tags */

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdatomic.h>

typedef struct __attribute__((aligned(16))) {
    void    *ptr;
    uint64_t tag;
} aba_ptr;

// Taking tagged pointers for all next, head and tail.
typedef struct q_node {
    int val;
    _Atomic(aba_ptr) next;
} q_node;

typedef struct aba_queue {
    _Atomic(aba_ptr) head;
    _Atomic(aba_ptr) tail;
} aba_queue;

typedef struct aba_fifo {
    aba_queue alloc_q; 
    aba_queue recycle_q;
} aba_fifo;

static aba_fifo *aba_fifo_create() {
    aba_fifo *q = (aba_fifo*)malloc(sizeof(aba_fifo));
    if (q == NULL) return NULL;

    q_node *alloc_sentinal = (q_node*)malloc(sizeof(q_node));
    if (alloc_sentinal == NULL) { 
        free(q); 
        return NULL; 
    }

    aba_ptr tmp0; 
    tmp0.ptr = NULL; 
    tmp0.tag = 0;
    atomic_store(&alloc_sentinal->next, tmp0);

    aba_ptr tmp1; 
    tmp1.ptr = alloc_sentinal; 
    tmp1.tag = 0;
    atomic_store(&q->alloc_q.head, tmp1);

    aba_ptr tmp2; 
    tmp2.ptr = alloc_sentinal; 
    tmp2.tag = 0;
    atomic_store(&q->alloc_q.tail, tmp2);

    q_node *recycle_sentinal = (q_node*)malloc(sizeof(q_node));
    if (recycle_sentinal == NULL) {
        free(alloc_sentinal);
        free(q);
        return NULL;
    }

    aba_ptr tmp3; 
    tmp3.ptr = NULL; 
    tmp3.tag = 0;
    atomic_store(&recycle_sentinal->next, tmp3);

    aba_ptr tmp4; 
    tmp4.ptr = recycle_sentinal; 
    tmp4.tag = 0;
    atomic_store(&q->recycle_q.head, tmp4);

    aba_ptr tmp5; 
    tmp5.ptr = recycle_sentinal; 
    tmp5.tag = 0;
    atomic_store(&q->recycle_q.tail, tmp5);

    return q;
}

static void aba_fifo_destroy(aba_fifo *q) {
    if (q == NULL) return;
    while (1) {
        aba_ptr alloc_old = atomic_load(&q->alloc_q.head);
        q_node *p = (q_node*)alloc_old.ptr;

        if (p == NULL) break;

        aba_ptr alloc_new = atomic_load(&p->next);

        if (alloc_new.ptr == NULL) { // only sentinal there
            free(p);
            aba_ptr z0; 
            z0.ptr = NULL; 
            z0.tag = 0;

            aba_ptr z1; 
            z1.ptr = NULL; 
            z1.tag = 0;
            atomic_store(&q->alloc_q.head, z0);
            atomic_store(&q->alloc_q.tail, z1);
            break;
        }

        aba_ptr newh; 
        newh.ptr = alloc_new.ptr; 
        newh.tag = alloc_old.tag + 1;

        if (atomic_compare_exchange_strong(&q->alloc_q.head, &alloc_old, newh)) { // CAS
            free(p);
        }
    }

    while (1) {
        aba_ptr recycle_old = atomic_load(&q->recycle_q.head);
        q_node *p = (q_node*)recycle_old.ptr;

        if (p == NULL) break;

        aba_ptr recycle_new = atomic_load(&p->next);

        if (recycle_new.ptr == NULL) {
            free(p);
            aba_ptr z2; 
            z2.ptr = NULL; 
            z2.tag = 0;

            aba_ptr z3; 
            z3.ptr = NULL; 
            z3.tag = 0;

            atomic_store(&q->recycle_q.head, z2);
            atomic_store(&q->recycle_q.tail, z3);
            break;
        }

        aba_ptr newh; 
        newh.ptr = recycle_new.ptr; 
        newh.tag = recycle_old.tag + 1;

        if (atomic_compare_exchange_strong(&q->recycle_q.head, &recycle_old, newh)) { // CAS
            free(p);
        }
    }
    free(q);
}

// Enqueue Operation for Lock-free FIFO queue (ABA tag)
static bool aba_fifo_enqueue(aba_fifo *q, int val) {
    q_node *n = NULL;

    while (1) {
        aba_ptr h = atomic_load(&q->recycle_q.head);
        aba_ptr t = atomic_load(&q->recycle_q.tail);
        q_node *hp = (q_node*)h.ptr;
        aba_ptr hn = atomic_load(&hp->next);

        aba_ptr h1 = atomic_load(&q->recycle_q.head);
        if (h.ptr == h1.ptr && h.tag == h1.tag) {

            if (h.ptr == t.ptr) {
                if (hn.ptr == NULL) break;  // empty
                aba_ptr newt; 
                newt.ptr = hn.ptr; 
                newt.tag = t.tag + 1;
                atomic_compare_exchange_strong(&q->recycle_q.tail, &t, newt); // help tail

            } 
            else {
                aba_ptr newh; 
                newh.ptr = hn.ptr; 
                newh.tag = h.tag + 1;

                if (atomic_compare_exchange_strong(&q->recycle_q.head, &h, newh)) { // CAS
                    n = hp;
                    break;
                }
            }
        }
    }

    if (n == NULL) {
        n = (q_node*)malloc(sizeof(q_node));
        if (n == NULL) return false;
    }

    n->val = val;
    aba_ptr z; 
    z.ptr = NULL; 
    z.tag = 0;
    atomic_store(&n->next, z);

    // Enqueue to alloc queue
    while (1) {
        aba_ptr t  = atomic_load(&q->alloc_q.tail);
        q_node *tp = (q_node*)t.ptr;
        aba_ptr tn = atomic_load(&tp->next);

        aba_ptr t1 = atomic_load(&q->alloc_q.tail);
        if (t.ptr == t1.ptr && t.tag == t1.tag) {

            if (tn.ptr == NULL) {
                aba_ptr new_tn; 
                new_tn.ptr = n; 
                new_tn.tag = tn.tag + 1;

                if (atomic_compare_exchange_strong(&tp->next, &tn, new_tn)) { // CAS

                    aba_ptr newt; 
                    newt.ptr = n; 
                    newt.tag = t.tag + 1;
                    atomic_compare_exchange_strong(&q->alloc_q.tail, &t, newt); // help tail CAS
                    return true;
                }
            } 
            else {
                aba_ptr newt; 
                newt.ptr = tn.ptr; 
                newt.tag = t.tag + 1;
                atomic_compare_exchange_strong(&q->alloc_q.tail, &t, newt); //CAS
            }
        }
    }
}

// Dequeue operation for Lock-free FIFO Queue (ABA tag)
static bool aba_fifo_dequeue(aba_fifo *q, int *val) {
    q_node *old_head = NULL;

    // Dequeue from alloc queue
    while (1) {
        aba_ptr h  = atomic_load(&q->alloc_q.head);
        aba_ptr t  = atomic_load(&q->alloc_q.tail);
        q_node *hp = (q_node*)h.ptr;
        aba_ptr hn = atomic_load(&hp->next);

        aba_ptr h1 = atomic_load(&q->alloc_q.head);
        if (h.ptr == h1.ptr && h.tag == h1.tag) {

            if (h.ptr == t.ptr) {
                if (hn.ptr == NULL) return false; // empty

                aba_ptr newt; 
                newt.ptr = hn.ptr; 
                newt.tag = t.tag + 1;
                atomic_compare_exchange_strong(&q->alloc_q.tail, &t, newt);   //CAS
            } 
            else {
                int value = ((q_node*)hn.ptr)->val;

                aba_ptr newh; 
                newh.ptr = hn.ptr; 
                newh.tag = h.tag + 1;

                if (atomic_compare_exchange_strong(&q->alloc_q.head, &h, newh)) { // CAS
                    if (val) *val = value;
                    old_head = hp;
                    break;
                }
            }
        }
    }

    // Enqueue old alloc sentinel into recycle queue
    aba_ptr z2; 
    z2.ptr = NULL; 
    z2.tag = 0;
    atomic_store(&old_head->next, z2);

    while (1) {
        aba_ptr t  = atomic_load(&q->recycle_q.tail);
        q_node *tp = (q_node*)t.ptr;
        aba_ptr tn = atomic_load(&tp->next);

        aba_ptr t1 = atomic_load(&q->recycle_q.tail);
        if (t.ptr == t1.ptr && t.tag == t1.tag) {

            if (tn.ptr == NULL) {
                aba_ptr new_tn; 
                new_tn.ptr = old_head; 
                new_tn.tag = tn.tag + 1;

                if (atomic_compare_exchange_strong(&tp->next, &tn, new_tn)) {   // CAS

                    aba_ptr newt; 
                    newt.ptr = old_head; 
                    newt.tag = t.tag + 1;
                    atomic_compare_exchange_strong(&q->recycle_q.tail, &t, newt); // CAS
                    return true;
                }
            } else {
                aba_ptr newt; 
                newt.ptr = tn.ptr; 
                newt.tag = t.tag + 1;
                atomic_compare_exchange_strong(&q->recycle_q.tail, &t, newt);   // CAS
            }
        }
    }
}

