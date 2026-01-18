#ifndef CACHE_BENCHMARK_WORKERS_H
#define CACHE_BENCHMARK_WORKERS_H

#include <stdint.h>

typedef struct {
    uint64_t iterations;
    void *counters;
    int thread_id;
    volatile int *start_flag;
} WorkerArgs;


void *worker_false_sharing_volatile(void *arg);
void *worker_aligned_volatile(void *arg);
void *worker_false_sharing_atomic(void *arg);
void *worker_aligned_atomic(void *arg);

#endif /* CACHE_BENCHMARK_WORKERS_H*/