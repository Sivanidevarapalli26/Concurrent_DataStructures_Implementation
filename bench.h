#include <stdio.h>
#include <sys/time.h>
#include <stdbool.h>
#include <pthread.h>
#include <string.h>
#include <stdlib.h>
#include <stdatomic.h>

typedef struct results {
    double operation_throughput;
    size_t operation_count;
} bm_results;

/*
 * Register the insert/append/enqueue function and
 * get/pop/ function that you would like the benchmark
 * to call.
 */
void bm_register_object_api(void *insert, void *get);


/*
 * Returns true if the benchmark has been initialized by
 * registering an object api, and false if not. You cannot
 * execute a benchmark until this function returns true.
 */
bool bm_initialized();


/*
 *
 */
bm_results *bm_run_benchmark(size_t thread_cnt, size_t record_cnt, void *object);

