#ifndef CACHE_BENCHMARK_COMMON_H
#define CACHE_BENCHMARK_COMMON_H

#include <stdint.h>
#include <stddef.h>

#define CACHE_LINE_SIZE 64
#define MAX_THREADS 64
#define DEFAULT_ITERATIONS 100000000ULL
#define DEFAULT_NUM_THREADS 4

typedef struct {
    char test_name[64];
    uint64_t iterations_per_thread;
    double duration_ms;
    double throughput_mops;
    double ops_per_thread_mops;
    int num_threads;
} BenchmarkResult;

typedef struct {
    char output_file[256];
    uint64_t iterations;
    int max_threads;
    int verbose;
} BenchmarkConfig;

#endif /* CACHE_BENCHMARK_COMMON */