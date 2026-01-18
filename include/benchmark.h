#ifndef CACHE_BECHMARK_BENCHMARK_H
#define CACHE_BECHMARK_BENCHMARK_H

#include "common.h"

BenchmarkResult benchmark_baseline(uint64_t iterations);
BenchmarkResult benchmark_false_sharing_volatile(int num_threads, uint64_t iterations);
BenchmarkResult benchmark_aligned_volatile(int num_threads, uint64_t iterations);
BenchmarkResult benchmark_false_sharing_atomic(int num_threads, uint64_t iterations);
BenchmarkResult benchmark_aligned_atomic(int num_threads, uint64_t iterations);

void benchmark_run_suite(int num_threads, uint64_t iterations, BenchmarkResult result[4]);

#endif /* CACHE_BENCHMARK_BENCHMARK_H */