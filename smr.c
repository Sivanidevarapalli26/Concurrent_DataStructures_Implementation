/*
 * smr.c - Epoch-Based Reclamation (Assignment 2, CSE 597)
 * Follows the idea described in PPoPP'18
 */

#include <malloc.h>
#include <stdlib.h>
#include "smr.h"

reserv_item_t *reservations;
atomic_size_t global_epoch = 0;
atomic_size_t threads_running = 0;
__thread size_t thread_id;

typedef struct smr_node_s {
    struct smr_node_s *next;
    void *node;
    size_t retired_epoch;
} smr_node_t;

static __thread smr_node_t *head = NULL;
static __thread smr_node_t *tail = NULL;
static __thread size_t epoch_counter = 0;
static __thread size_t list_counter = 0;

static const size_t epoch_freq = 100;
static const size_t empty_freq = 100;

static void try_empty_list(void)
{
    // Locate the minimum reservation
    size_t thread_cnt = atomic_load(&threads_running);
    size_t max_safe_epoch = atomic_load(&reservations[0].value);
    for (size_t i = 1; i < thread_cnt; i++) {
        size_t epoch = atomic_load(&reservations[i].value);
        if (epoch < max_safe_epoch)
            max_safe_epoch = epoch;
    }
    // Scan the retired list and deallocate memory blocks
    smr_node_t *next;
    while (head != NULL) {
        if (head->retired_epoch >= max_safe_epoch) {
            return;
        }
        next = head->next;
        free(head->node);
        free(head);
        head = next;
        list_counter--;
    }
    tail = NULL;
}

void smr_retire(void *node)
{
    size_t retired_epoch = atomic_load(&global_epoch);

    // Append the retired node to the list
    smr_node_t *n = malloc(sizeof(smr_node_t));
    if (!n) {
        fprintf(stderr, "ran out of memory!\n");
        exit(1);
    }
    n->retired_epoch = retired_epoch;
    n->node = node;
    n->next = NULL;
    if (!head) {
        head = n;
    } else {
        tail->next = n;
    }
    tail = n;
    epoch_counter++;
    if (epoch_counter % epoch_freq == 0)
        atomic_fetch_add(&global_epoch, 1);
    list_counter++;
    if (list_counter % empty_freq == 0)
        try_empty_list();
}
