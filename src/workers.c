#include <stdatomic.h>
#include "workers.h"
#include "counters.h"
#include "timing.h"

void *worker_false_sharing_volatile(void *arg) {
    WorkerArgs *args = (WorkerArgs *)arg;
    PackedCounters *counters = (PackedCounters *)args->counters;
    int tid = args->thread_id;
    uint64_t iters = args->iterations;

    while (!*args->start_flag) {
        cpu_pause();
    }

    volatile uint64_t *counter = &counters->counters[tid % 8];
    for (uint64_t i = 0; i < iters; ++i) {
        (*counter)++;
    }

    return NULL;
}

void *worker_aligned_volatile(void *arg) {
    WorkerArgs *args = (WorkerArgs *)arg;
    AlignedCounter *counters = (AlignedCounter *)args->counters;
    int tid = args->thread_id;
    uint64_t iters = args->iterations;

    while (!*args->start_flag) {
        cpu_pause();
    }

    volatile uint64_t *counter = &counters[tid].value;
    for (uint64_t i = 0; i < iters; ++i) {
        (*counter)++;
    }

    return NULL;
}

void *worker_false_sharing_atomic(void *arg) {
    WorkerArgs *args = (WorkerArgs *)arg;
    PackedAtomicCounters *counters = (PackedAtomicCounters *)args->counters;
    int tid = args->thread_id;
    uint64_t iters = args->iterations;

    while (!*args->start_flag) {
        cpu_pause();
    }

    _Atomic uint64_t *counter = &counters->counters[tid % 8];
    for (uint64_t i = 0; i < iters; ++i) {
        atomic_fetch_add_explicit(counter, 1, memory_order_relaxed);
    }

    return NULL;
}

void *worker_aligned_atomic(void *arg) {
    WorkerArgs *args = (WorkerArgs *)arg;
    AlignedAtomicCounter *counters = (AlignedAtomicCounter *)args->counters;
    int tid = args->thread_id;
    uint64_t iters = args->iterations;

    while (!*args->start_flag) {
        cpu_pause();
    }

    _Atomic uint64_t *counter = &counters[tid].value;
    for (uint64_t i = 0; i < iters; ++i) {
        atomic_fetch_add_explicit(counter, 1, memory_order_relaxed);
    }

    return NULL;
}