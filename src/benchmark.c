#define _GNU_SOURCE
#include <pthread.h>
#include <string.h>
#include "benchmark.h"
#include "counters.h"
#include "workers.h"
#include "timing.h"

static BenchmarkResult make_result(const char *name, int num_threads,
                                    uint64_t iterations, double duration_ms) {
    uint64_t total_ops = (uint64_t)num_threads * iterations;
    double throughput_mops = (total_ops / 1000000.0) / (duration_ms / 1000.0);

    BenchmarkResult result = {
        .num_threads = num_threads,
        .iterations_per_thread = iterations,
        .duration_ms = duration_ms,
        .throughput_mops = throughput_mops,
        .ops_per_thread_mops = throughput_mops / num_threads
    };
    strncpy(result.test_name, name, sizeof(result.test_name) - 1);
    result.test_name[sizeof(result.test_name) - 1] = '\0';

    return result;
}

BenchmarkResult benchmark_baseline(uint64_t iterations) {
    volatile uint64_t counter = 0;

    double start = get_time_ms();

    for (uint64_t i = 0; i < iterations; ++i) {
        counter++;
    }

    double duration_ms = get_time_ms() - start;

    (void)counter;
    return make_result("single_thread_baseline", 1, iterations, duration_ms);
}

BenchmarkResult benchmark_false_sharing_volatile(int num_threads, uint64_t iterations) {
    PackedCounters counters;
    packed_counters_init(&counters);

    pthread_t threads[MAX_THREADS];
    WorkerArgs args[MAX_THREADS];
    volatile int start_flag = 0;

    for (int i = 0; i < num_threads; ++i) {
        args[i].thread_id = i;
        args[i].iterations = iterations;
        args[i].start_flag = &start_flag;
        args[i].counters = &counters;
        pthread_create(&threads[i], NULL, worker_false_sharing_volatile, &args[i]);
    }

    double start = get_time_ms();
    start_flag = 1;
    memory_barrier();

    for (int i = 0; i < num_threads; ++i) {
        pthread_join(threads[i], NULL);
    }

    double duration_ms = get_time_ms() - start;
    return make_result("false_sharing_volatile", num_threads, iterations, duration_ms);
}

BenchmarkResult benchmark_aligned_volatile(int num_threads, uint64_t iterations) {
    AlignedCounter *counters = aligned_counters_create(num_threads);
    if (!counters) {
        return make_result("no_false_sharing_volatile", num_threads, iterations, -1.0);
    }

    pthread_t threads[MAX_THREADS];
    WorkerArgs args[MAX_THREADS];
    volatile int start_flag = 0;

    for (int i = 0; i < num_threads; ++i) {
        args[i].thread_id = i;
        args[i].iterations = iterations;
        args[i].start_flag = &start_flag;
        args[i].counters = counters;
        pthread_create(&threads[i], NULL, worker_aligned_volatile, &args[i]);
    }

    double start = get_time_ms();
    start_flag = 1;
    memory_barrier();

    for (int i = 0; i < num_threads; ++i) {
        pthread_join(threads[i], NULL);
    }

    double duration_ms = get_time_ms() - start;
    aligned_counters_destroy(counters);

    return make_result("no_false_sharing_volatile", num_threads, iterations, duration_ms);
}

BenchmarkResult benchmark_false_sharing_atomic(int num_threads, uint64_t iterations) {
    PackedAtomicCounters counters;
    packed_atomic_counters_init(&counters);

    pthread_t threads[MAX_THREADS];
    WorkerArgs args[MAX_THREADS];
    volatile int start_flag = 0;

    for (int i = 0; i < num_threads; ++i) {
        args[i].thread_id = i;
        args[i].iterations = iterations;
        args[i].start_flag = &start_flag;
        args[i].counters = &counters;
        pthread_create(&threads[i], NULL, worker_false_sharing_atomic, &args[i]);
    }

    double start = get_time_ms();
    start_flag = 1;
    memory_barrier();

    for (int i = 0; i < num_threads; ++i) {
        pthread_join(threads[i], NULL);
    }

    double duration_ms = get_time_ms() - start;
    return make_result("false_sharing_atomic", num_threads, iterations, duration_ms);
}

BenchmarkResult benchmark_aligned_atomic(int num_threads, uint64_t iterations) {
    AlignedAtomicCounter *counters = aligned_atomic_counters_create(num_threads);
    if (!counters) {
        return make_result("no_false_sharing_atomic", num_threads, iterations, -1.0);
    }

    pthread_t threads[MAX_THREADS];
    WorkerArgs args[MAX_THREADS];
    volatile int start_flag = 0;

    for (int i = 0; i < num_threads; ++i) {
        args[i].thread_id = i;
        args[i].iterations = iterations;
        args[i].start_flag = &start_flag;
        args[i].counters = counters;
        pthread_create(&threads[i], NULL, worker_aligned_atomic, &args[i]);
    }

    double start = get_time_ms();
    start_flag = 1;
    memory_barrier();

    for (int i = 0; i < num_threads; ++i) {
        pthread_join(threads[i], NULL);
    }

    double duration_ms = get_time_ms() - start;
    aligned_atomic_counters_destroy(counters);

    return make_result("no_false_sharing_atomic", num_threads, iterations, duration_ms);
}

void benchmark_run_suite(int num_threads, uint64_t iterations, BenchmarkResult results[4]) {
    results[0] = benchmark_false_sharing_volatile(num_threads, iterations);
    results[1] = benchmark_aligned_volatile(num_threads, iterations);
    results[2] = benchmark_false_sharing_atomic(num_threads, iterations);
    results[3] = benchmark_aligned_atomic(num_threads, iterations);
}