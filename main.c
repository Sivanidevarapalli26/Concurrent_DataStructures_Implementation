#include "bench.h"
#include "dummy.h"

/* Add other queue implementations here */
int main(int argc, char **argv) {
    dummy_queue *d_q = dummy_create();

    bm_register_object_api(dummy_enqueue, dummy_dequeue);
    bm_results *d_res = bm_run_benchmark(16, 100000000, d_q);

    printf("Dummy Queue Time: %f\n", d_res->operation_throughput);
	return 0;
}
