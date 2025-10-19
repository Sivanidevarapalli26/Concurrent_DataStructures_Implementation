#include "bench.h"
#include "lockbased_lifo.h"
#include "lockbased_fifo.h"

/* Add other queue implementations here */
int main(int argc, char **argv) {
    /*dummy_queue *d_q = dummy_create();

    bm_register_object_api(dummy_enqueue, dummy_dequeue);
    bm_results *d_res = bm_run_benchmark(16, 100000000, d_q);

    printf("Dummy Queue Time: %f\n", d_res->operation_throughput);
	return 0; */
    // Question-5.1
    lifo_stack *st = lifo_create();
    if(st==NULL){
        fprintf(stderr, "Stack creation failure detected\n");
        return 1;
    }
    bm_register_object_api(lifo_push,lifo_pop);
    bm_results *st_res = bm_run_benchmark(16, 100000000, st);

    printf("Lock-based LIFO stack throughput is = %f\n",
    st_res->operation_throughput);

    lifo_destroy(st);
    free(st_res);
    //Question-5.2
    fifo_queue *q = fifo_create();
    if(q==NULL){
        fprintf(stderr, "Queue creation failure detected\n");
        return 1;
    }
    bm_register_object_api(fifo_enqueue,fifo_dequeue);
    bm_results *q_res = bm_run_benchmark(16, 100000000, q);

    printf("Lock-based FIFO Queue throughput is = %f\n", q_res->operation_throughput);

    fifo_destroy(q);
    free(q_res);
    
    return 0;
}
