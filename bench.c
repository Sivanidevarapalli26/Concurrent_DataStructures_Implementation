#include "bench.h"
#include "smr.h"

static bool (*insert_func)(void *, int);
static bool (*get_func)(void *, int *);
static bool initialized = false;

static int *test_data = NULL;

typedef struct thread_args {
    void *object;
    int *data_start;
    size_t cnt;
} thread_args;

static thread_args *arg_array;

static void destroy_test_data();


static bm_results *create_bm_results() 
{
    bm_results *results = calloc(1, sizeof(bm_results));

    return results;
}


static bool init_test_data(size_t data_amount) 
{
    if (test_data) destroy_test_data();

    test_data = malloc(sizeof(int) * data_amount);
    if (!test_data) return false;

    for (size_t i=0; i<data_amount; i++) {
        test_data[i] = random();
    }

    return true;
}


static void destroy_test_data()
{
    free(test_data);
    test_data = NULL;
}


/*
 * Returns the time elapsed between a start and stop point (based on provided timevals)
 * in microseconds.
 *
 * Behavior is undefined if the stop time is earlier than the start time.
 */
#if 0
static inline size_t timeval_delta(struct timeval start, struct timeval stop) 
{
    return (stop.tv_sec - stop.tv_sec) * 1e6 + (stop.tv_usec - start.tv_usec);
}
#endif

static inline size_t get_time()
{
    struct timeval time;
    gettimeofday(&time, NULL);

    return time.tv_sec * 1e6 + time.tv_usec;
}


static void *worker_thread(void *_args)
{
    thread_args *args = (thread_args *) _args;

	thread_id = atomic_fetch_add(&threads_running, 1);
    for (size_t i=0; i<args->cnt; i++) {
        int res;
        insert_func(args->object, test_data[i]);
        get_func(args->object, &res);
    }

    return NULL;
}


void bm_register_object_api(void *insert, void *get)
{
    insert_func = (bool (*)(void *, int)) insert;
    get_func = (bool (*)(void *, int *)) get;
    initialized = true;
}


bool bm_initialized()
{
    return initialized;
}


static bm_results *producer_consumer_bench(void *object, size_t thread_cnt, size_t record_cnt)
{
    pthread_t *threads = malloc(sizeof(pthread_t) * thread_cnt);
    if (!threads) goto error;

    arg_array = calloc(thread_cnt, sizeof(thread_args));
    if (!arg_array) goto error_threads;

    if (!init_test_data(record_cnt)) goto error_arg;

    size_t per_thread = record_cnt / thread_cnt;

    bm_results *results = create_bm_results();
    if (!results) goto error_data;

    size_t start = get_time();
    for (size_t i=0; i<thread_cnt; i++) {
        arg_array[i].object = object;
        arg_array[i].data_start = test_data + i*per_thread;
        /*
         * For the last thread, we want to make sure to pick up any excess
         * records due to the record_cnt not being evenly divisible by the
         * thread_cnt.
         */
        arg_array[i].cnt = (i < thread_cnt - 1) 
                                ? per_thread
                                : per_thread + (record_cnt % thread_cnt);

        pthread_create(&threads[i], NULL, worker_thread, &arg_array[i]);
    }

    for (size_t i=0; i<thread_cnt; i++) {
        pthread_join(threads[i], NULL);
    }

    size_t stop = get_time();

    results->operation_throughput = (double) (stop - start) / (double) (2 * record_cnt);
    results->operation_count = 2 * record_cnt;

    free(threads);
    free(arg_array);
    destroy_test_data();
    return results;

    
    free(results);

error_data:
    destroy_test_data();

error_arg:
    free(arg_array);

error_threads:
    free(threads);

error:
    return NULL;
}


bm_results *bm_run_benchmark(size_t thread_cnt, size_t record_cnt, void *object)
{
    if (thread_cnt < 1) {
        fprintf(stderr, "[E] bm_run_benchmark:\tThread count must be strictly greater than 0.\n");
        goto error;
    }

	reservations = aligned_alloc(sizeof(*reservations), thread_cnt * sizeof(*reservations));
	if (!reservations) {
		fprintf(stderr, "ran out of memory when allocating reservations.\n");
		goto error;
	}
	smr_init(thread_cnt);

    return producer_consumer_bench(object, thread_cnt, record_cnt);

error:
    return NULL;
}
