#define _GNU_SOURCE
#ifndef CACHE_BENCHMARK_TIMING_H
#define CACHE_BENCHMARK_TIMING_H

double get_time_ms(void);


static inline void cpu_pause(void) {
    __asm__ volatile("yield" ::: "memory");
}

static inline void memory_barrier(void) {
    __sync_synchronize();
}

#endif /* CACHE_BENCHMARK_TIMING_H */