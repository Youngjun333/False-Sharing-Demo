#include <stdint.h>
#include <stdalign.h>
#include <stdatomic.h>
#include "common.h"

#ifndef CACHE_BENCHMARK_COUNTERS_H
#define CACHE_BENCHMARK_COUNTERS_H

/* False Sharing */
typedef struct {
    uint64_t counters[8];
} PackedCounters;

typedef struct {
    _Atomic uint64_t counters[8];
} PackedAtomicCounters;

/* No False Sharing */
typedef struct {
    alignas(CACHE_LINE_SIZE) uint64_t value;
    char padding[CACHE_LINE_SIZE - sizeof(uint64_t)];
} AlignedCounter;

typedef struct {
    alignas(CACHE_LINE_SIZE) _Atomic uint64_t value;
    char padding[CACHE_LINE_SIZE - sizeof(_Atomic uint64_t)];
} AlignedAtomicCounter;

void packed_counters_init(PackedCounters *counters);
void packed_atomic_counters_init(PackedAtomicCounters *counters);
AlignedCounter *aligned_counters_create(int count);
void aligned_counters_destroy(AlignedCounter *counters);
AlignedAtomicCounter *aligned_atomic_counters_create(int count);
void aligned_atomic_counters_destroy(AlignedAtomicCounter *counters);

#endif /* CACHE_BENCHMARK_COUNTERS_H */