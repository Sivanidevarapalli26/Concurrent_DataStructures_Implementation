/* Implementing LIFO stack with ABA tags */

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdatomic.h>

typedef struct st_node {
    int value;
    struct st_node *next;   // next is not tagged
} st_node;

//Using 16-byte ABA tagged pointer
typedef struct __attribute__((aligned(16))) {
    st_node  *ptr;
    uint64_t  tag;
} tagged_ptr;

typedef struct aba_lifo {
    _Atomic(tagged_ptr) alloc_st; // alloc stack
    _Atomic(tagged_ptr) recycle_st;  // recycle stack
} aba_lifo;

static aba_lifo *aba_lifo_create() {
    aba_lifo *st = (aba_lifo *)malloc(sizeof(aba_lifo));
    if (st==NULL) return NULL;

    tagged_ptr p = (tagged_ptr){ 
        .ptr = NULL,
         .tag = 0 
    };

    atomic_store(&st->alloc_st, p);
    atomic_store(&st->recycle_st, p);

    return st;
}

static void aba_lifo_destroy(aba_lifo *st) {
    if (st==NULL) return;

    while (1) {
        tagged_ptr alloc_old = atomic_load(&st->alloc_st);
        st_node *p = alloc_old.ptr;

        if (p==NULL) break;

        tagged_ptr alloc_new = (tagged_ptr){ 
            .ptr = p->next, 
            .tag = alloc_old.tag + 1 
        };

        if (atomic_compare_exchange_strong(&st->alloc_st, &alloc_old, alloc_new)) { //CAS
            free(p);
        }
    }
    

    while (1) {
        tagged_ptr recycle_old = atomic_load(&st->recycle_st);
        st_node *p = recycle_old.ptr;

        if (p==NULL) break;

        tagged_ptr recycle_new = (tagged_ptr){ 
            .ptr = p->next, 
            .tag = recycle_old.tag + 1 
        };

        if (atomic_compare_exchange_strong(&st->recycle_st, &recycle_old, recycle_new)) { //CAS
            free(p);
        }
    }

    free(st);
}

// Push operation for Lock-free ABA tag approach
static bool aba_lifo_push(aba_lifo *st, int val) {
    st_node *node=NULL;

    while (1) {
        tagged_ptr recycle_old = atomic_load(&st->recycle_st);

        st_node *p = recycle_old.ptr;

        if (p==NULL) break; 

        tagged_ptr recycle_new = (tagged_ptr){ 
            .ptr = p->next, 
            .tag = recycle_old.tag + 1 
        };

        if (atomic_compare_exchange_strong(&st->recycle_st, &recycle_old, recycle_new)) { //CAS
            node = p;
            break;
        }
    }

    if(node==NULL) {
        node = (st_node *)malloc(sizeof(st_node));
        if(node==NULL) return false;
    }
    node->value = val;

    while (1) {

        tagged_ptr alloc_old = atomic_load(&st->alloc_st);

        node->next = alloc_old.ptr;

        tagged_ptr alloc_new = (tagged_ptr){ 
            .ptr = node, 
            .tag = alloc_old.tag + 1 
        };
        if (atomic_compare_exchange_strong(&st->alloc_st, &alloc_old, alloc_new)) // CAS
            return true;
    }
}

//Pop operation for Lock-free ABA approach
static bool aba_lifo_pop(aba_lifo *st, int *val) {
    st_node *p=NULL;

    while (1) {
        tagged_ptr alloc_old = atomic_load(&st->alloc_st);
        p = alloc_old.ptr;

        if (p==NULL) return false;

        tagged_ptr alloc_new = (tagged_ptr){ 
            .ptr = p->next, 
            .tag = alloc_old.tag + 1 
        };

        if (atomic_compare_exchange_strong(&st->alloc_st, &alloc_old, alloc_new)) //CAS
            break;
    }

    if (val) *val = p->value;

    // pushing node to recycle stack
    while (1) {
        tagged_ptr recycle_old = atomic_load(&st->recycle_st);
        p->next = recycle_old.ptr;
        tagged_ptr recycle_new = (tagged_ptr){ .ptr = p, .tag = recycle_old.tag + 1 };

        if (atomic_compare_exchange_strong(&st->recycle_st, &recycle_old, recycle_new)) //CAS
            return true;
    }
}

