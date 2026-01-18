#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdalign.h>
#include "output.h"

void output_print_result(const BenchmarkResult *result) {
    printf("%-30s | Threads: %2d | Duration: %10.2f ms | Throughput: %10.2f Mops/s\n",
           result->test_name,
           result->num_threads,
           result->duration_ms,
           result->throughput_mops);
}

void output_print_header(const char *title) {
    printf("\n=== %s ===\n", title);
}

void output_print_speedup(const char *label, double speedup) {
    printf("  -> Speedup from removing false sharing (%s): %.2fx\n", label, speedup);
}

void output_print_memory_layout(void) {
    printf("\n=== Memory Layout Information ===\n");
    printf("Cache line size (assumed): %d bytes\n", CACHE_LINE_SIZE);
    printf("sizeof(PackedCounters): %zu bytes\n", sizeof(PackedCounters));
    printf("sizeof(AlignedCounter): %zu bytes\n", sizeof(AlignedCounter));
    printf("sizeof(AlignedAtomicCounter): %zu bytes\n", sizeof(AlignedAtomicCounter));

    printf("\nAlignment verification:\n");
    printf("  alignof(AlignedCounter): %zu bytes\n", alignof(AlignedCounter));
    printf("  alignof(AlignedAtomicCounter): %zu bytes\n", alignof(AlignedAtomicCounter));

    PackedCounters packed;
    printf("\nPacked counters addresses (expect same cache line):\n");
    for (int i = 0; i < 4; ++i) {
        printf("  Counter[%d] at: %p (cache line: %lu)\n",
               i, (void *)&packed.counters[i],
               (unsigned long)((uintptr_t)&packed.counters[i] / CACHE_LINE_SIZE));
    }

    AlignedCounter *aligned = aligned_counters_create(4);
    if (aligned) {
        printf("\nAligned counters addresses (expect different cache lines):\n");
        for (int i = 0; i < 4; ++i) {
            printf("  Counter[%d] at: %p (cache line: %lu)\n",
                   i, (void *)&aligned[i].value,
                   (unsigned long)((uintptr_t)&aligned[i].value / CACHE_LINE_SIZE));
        }
        aligned_counters_destroy(aligned);
    }
}

void output_print_summary(void) {
    printf("\n=== Summary ===\n");
    printf("False sharing occurs when multiple threads access different data\n");
    printf("that happens to reside on the same cache line. This causes the\n");
    printf("cache coherence protocol to invalidate and transfer cache lines\n");
    printf("between cores, even though threads aren't sharing actual data.\n\n");
    printf("The 'alignas(64)' directive ensures each counter is on its own\n");
    printf("cache line, eliminating false sharing and allowing threads to\n");
    printf("work independently without cache line contention.\n");
}

void csv_write_header(FILE *fp) {
    fprintf(fp, "test_name,num_threads,iterations_per_thread,"
                "duration_ms,throughput_mops,ops_per_thread_mops\n");
}

void csv_write_row(FILE *fp, const BenchmarkResult *result) {
    fprintf(fp, "%s,%d,%lu,%.3f,%.3f,%.3f\n",
            result->test_name,
            result->num_threads,
            (unsigned long)result->iterations_per_thread,
            result->duration_ms,
            result->throughput_mops,
            result->ops_per_thread_mops);
}

FILE *csv_open(const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp) {
        csv_write_header(fp);
    }
    return fp;
}

void csv_close(FILE *fp) {
    if (fp) {
        fclose(fp);
    }
}