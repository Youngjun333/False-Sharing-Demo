#!/bin/bash

BENCHMARK_BIN="${1:-./build/cache_benchmark_perf}"
OUTPUT_DIR="${2:-./results}"
THREADS="${3:-4}"
ITERATIONS="${4:-50000000}"

mkdir -p "$OUTPUT_DIR"
TIMESTAMP=$(date +%Y%m%d_%H%M%S)

echo "╔══════════════════════════════════════════════════════════════╗"
echo "║        Cache Benchmark with Performance Counters             ║"
echo "╚══════════════════════════════════════════════════════════════╝"
echo ""
echo "Configuration:"
echo "  Binary: $BENCHMARK_BIN"
echo "  Threads: $THREADS"
echo "  Iterations: $ITERATIONS"

if ! command -v perf &> /dev/null; then
    echo ""
    echo "Warning: perf not found, running without hardware counters"
    echo "Install with: sudo apt install linux-tools-generic"
    echo ""
    "$BENCHMARK_BIN" -t "$THREADS" -i "$ITERATIONS" -v -o "$OUTPUT_DIR/results_${TIMESTAMP}.csv"
    exit 0
fi

echo ""
echo "=== Running with perf stat ==="
perf stat -e cycles,instructions,cache-references,cache-misses,L1-dcache-loads,L1-dcache-load-misses \
    "$BENCHMARK_BIN" -t "$THREADS" -i "$ITERATIONS" -v -o "$OUTPUT_DIR/results_${TIMESTAMP}.csv" 2>&1 | tee "$OUTPUT_DIR/perf_${TIMESTAMP}.txt"

echo ""
echo "Results saved to:"
echo "  $OUTPUT_DIR/results_${TIMESTAMP}.csv"
echo "  $OUTPUT_DIR/perf_${TIMESTAMP}.txt"
