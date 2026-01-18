#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>

#include "common.h"
#include "benchmark.h"
#include "output.h"

static void print_usage(const char *program_name)
{
    printf("Usage: %s [options]\n", program_name);
    printf("\nCache Behavior Microbenchmark Suite - False Sharing Demo\n\n");
    printf("Options:\n");
    printf("  -t, --threads N     Maximum number of threads (default: %d)\n",
           DEFAULT_NUM_THREADS);
    printf("  -i, --iterations N  Iterations per thread (default: %llu)\n",
           (unsigned long long)DEFAULT_ITERATIONS);
    printf("  -o, --output FILE   Output CSV file (default: benchmark_results.csv)\n");
    printf("  -v, --verbose       Show memory layout information\n");
    printf("  -h, --help          Show this help message\n");
}

static BenchmarkConfig parse_args(int argc, char *argv[])
{
    BenchmarkConfig config = {
        .max_threads = DEFAULT_NUM_THREADS,
        .iterations = DEFAULT_ITERATIONS,
        .verbose = 0
    };
    strncpy(config.output_file, "benchmark_results.csv", sizeof(config.output_file) - 1);

    static struct option long_options[] = {
        {"threads",    required_argument, 0, 't'},
        {"iterations", required_argument, 0, 'i'},
        {"output",     required_argument, 0, 'o'},
        {"verbose",    no_argument,       0, 'v'},
        {"help",       no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "t:i:o:vh", long_options, NULL)) != -1) {
        switch (opt) {
            case 't':
                config.max_threads = atoi(optarg);
                if (config.max_threads > MAX_THREADS) {
                    config.max_threads = MAX_THREADS;
                }
                break;
            case 'i':
                config.iterations = strtoull(optarg, NULL, 10);
                break;
            case 'o':
                strncpy(config.output_file, optarg, sizeof(config.output_file) - 1);
                break;
            case 'v':
                config.verbose = 1;
                break;
            case 'h':
                print_usage(argv[0]);
                exit(0);
            default:
                print_usage(argv[0]);
                exit(1);
        }
    }

    return config;
}

static int generate_thread_counts(int max_threads, int *counts)
{
    int n = 0;

    for (int t = 1; t <= max_threads; t *= 2) {
        counts[n++] = t;
    }

    if (counts[n - 1] != max_threads) {
        counts[n++] = max_threads;
    }

    return n;
}

int main(int argc, char *argv[])
{
    BenchmarkConfig config = parse_args(argc, argv);

    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║     Cache Behavior Microbenchmark Suite - False Sharing      ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n");

    printf("\nConfiguration:\n");
    printf("  Max threads: %d\n", config.max_threads);
    printf("  Iterations per thread: %llu\n", (unsigned long long)config.iterations);
    printf("  Hardware concurrency: %ld\n", sysconf(_SC_NPROCESSORS_ONLN));

    if (config.verbose) {
        output_print_memory_layout();
    }

    FILE *csv = csv_open(config.output_file);
    if (!csv) {
        fprintf(stderr, "Error: Could not open %s for writing\n", config.output_file);
        return 1;
    }

    output_print_header("Single-Threaded Baseline");
    BenchmarkResult baseline = benchmark_baseline(config.iterations);
    output_print_result(&baseline);
    csv_write_row(csv, &baseline);

    int thread_counts[16];
    int num_counts = generate_thread_counts(config.max_threads, thread_counts);

    for (int c = 0; c < num_counts; ++c) {
        int num_threads = thread_counts[c];
        char header[64];
        snprintf(header, sizeof(header), "%d Thread(s)", num_threads);
        output_print_header(header);

        BenchmarkResult results[4];
        benchmark_run_suite(num_threads, config.iterations, results);

        for (int i = 0; i < 4; ++i) {
            output_print_result(&results[i]);
            csv_write_row(csv, &results[i]);
        }

        if (num_threads > 1) {
            double speedup_vol = results[1].throughput_mops / results[0].throughput_mops;
            double speedup_atomic = results[3].throughput_mops / results[2].throughput_mops;
            output_print_speedup("volatile", speedup_vol);
            output_print_speedup("atomic", speedup_atomic);
        }
    }

    csv_close(csv);
    printf("\nResults written to: %s\n", config.output_file);

    output_print_summary();

    return 0;
}