#pragma once

#include <stdatomic.h>

// Used internally
typedef struct reserv_item_s {
    atomic_size_t value;
    char pad[64 - sizeof(atomic_size_t)];
} reserv_item_t;

extern reserv_item_t *reservations;
extern atomic_size_t global_epoch;
extern atomic_size_t threads_running;
extern __thread size_t thread_id;

static inline void smr_init(size_t thread_cnt)
{
    atomic_init(&threads_running, 0);
    for (size_t i = 0; i < thread_cnt; i++)
        atomic_init(&reservations[i].value, SIZE_MAX);
}

// Use only these in your code
static inline void smr_start_op(void)
{
    size_t epoch = atomic_load(&global_epoch);
    atomic_store(&reservations[thread_id].value, epoch);
}

static inline void smr_end_op(void)
{
    atomic_store(&reservations[thread_id].value, SIZE_MAX);
}

void smr_retire(void *node);
