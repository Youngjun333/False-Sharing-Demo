#include <stdlib.h>
#include <string.h>
#include "counters.h"

void packed_counters_init(PackedCounters *counters)
{
    memset(counters, 0, sizeof(*counters));
}

void packed_atomic_counters_init(PackedAtomicCounters *counters)
{
    for (int i = 0; i < 8; ++i) {
        atomic_store(&counters->counters[i], 0);
    }
}

AlignedCounter *aligned_counters_create(int count)
{
    AlignedCounter *counters = aligned_alloc(CACHE_LINE_SIZE, count * sizeof(AlignedCounter));

    if (counters) {
        memset(counters, 0, count * sizeof(AlignedCounter));
    }

    return counters;
}

void aligned_counters_destroy(AlignedCounter *counters)
{
    free(counters);
}

AlignedAtomicCounter *aligned_atomic_counters_create(int count)
{
    AlignedAtomicCounter *counters = aligned_alloc(CACHE_LINE_SIZE, count * sizeof(AlignedAtomicCounter));

    if (counters) {
        for (int i = 0; i < count; ++i) {
            atomic_store(&counters[i].value, 0);
        }
    }

    return counters;
}

void aligned_atomic_counters_destroy(AlignedAtomicCounter *counters)
{
    free(counters);
}