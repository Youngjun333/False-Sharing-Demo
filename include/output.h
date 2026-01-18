#ifndef CACHE_BENCHMARK_OUTPUT_H
#define CACHE_BENCHMARK_OUTPUT_H

#include <stdio.h>
#include "common.h"
#include "counters.h"

void output_print_result(const BenchmarkResult *result);
void output_print_header(const char *title);
void output_print_speedup(const char *label, double speedup);
void output_print_memory_layout(void);
void output_print_summary(void);

/* CSV Output */
void csv_write_header(FILE *fp);
void csv_write_row(FILE *fp, const BenchmarkResult *result);
FILE *csv_open(const char *filename);
void csv_close(FILE *fp);

#endif /* CACHE_BENCHMARK_OUTPUT_H */