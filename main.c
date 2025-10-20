#include "bench.h"
#include "lockbased_lifo.h"
#include "lockbased_fifo.h"
#include "lockfree_lifo_EBR.h"
#include "lockfree_fifo_EBR.h"
#include "lockfree_lifo_ABA.h"
#include "lockfree_fifo_ABA.h"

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

    printf("Lock-based LIFO stack throughput is = %f\n", st_res->operation_throughput);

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

    //Question-5.3
    ebr_stack *stk = ebr_lifo_create();
    if (stk==NULL){
        fprintf(stderr, "Lock-free LIFO stack(EBR) creation failure detected\n");
        return 1;
    }
    bm_register_object_api(ebr_lifo_push, ebr_lifo_pop);

    bm_results *ebr_st_res = bm_run_benchmark(16, 100000000, stk);

    if (ebr_st_res) {
        printf("Lock-free LIFO stack(EBR) Throughput is =  %f\n", ebr_st_res->operation_throughput);
        free(ebr_st_res);
    }
    ebr_lifo_destroy(stk);
    
    //Question-5.4
    ebr_queue *ebr_q = ebr_fifo_create();
    if (ebr_q==NULL) { 
        fprintf(stderr, "Lock-free FIFO queue(EBR) creation failure detected\n"); 
        return 1; 
    }
    bm_register_object_api(ebr_fifo_enqueue, ebr_fifo_dequeue);

    bm_results *ebr_q_res = bm_run_benchmark(16, 100000000, ebr_q);

    printf("Lock-free FIFO queue(EBR) Throughput is = %f\n", ebr_q_res->operation_throughput);
    ebr_fifo_destroy(ebr_q);
    free(ebr_q_res);

    //Question-5.5
    aba_lifo *aba_st = aba_lifo_create();
    if (aba_st==NULL) {
        fprintf(stderr, "Lock-free LIFO stack(ABA) creation failure detected\n");
        return 1;
    }
    bm_register_object_api(aba_lifo_push, aba_lifo_pop);

    bm_results *aba_res = bm_run_benchmark(16, 100000000, aba_st);

    printf("Lock-free LIFO stack(ABA) Throughput is = %f\n", aba_res->operation_throughput);
    aba_lifo_destroy(aba_st);
    free(aba_res);

    //Question-5.6
    aba_fifo *aba_q = aba_fifo_create();
    if (aba_q==NULL) {
        fprintf(stderr, "Lock-free FIFO queue(ABA) creation failure detected\n");
        return 1;
    }
    bm_register_object_api(aba_fifo_enqueue, aba_fifo_dequeue);

    bm_results *aba_q_res = bm_run_benchmark(16, 100000000, aba_q);

    printf("Lock-free FIFO queue(ABA) Throughput is = %f\n", aba_q_res->operation_throughput);
    aba_fifo_destroy(aba_q);
    free(aba_q_res);

    return 0;
}
