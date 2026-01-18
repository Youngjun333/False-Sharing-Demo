CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -I$(INC_DIR)
LDFLAGS = -pthread

# Optimization flags
RELEASE_FLAGS = -O3 -march=native -DNDEBUG
DEBUG_FLAGS = -g -O0 -DDEBUG
PERF_FLAGS = -O3 -march=native -fno-omit-frame-pointer -g

# Directories
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
RESULTS_DIR = results

# Source files
SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/benchmark.c \
       $(SRC_DIR)/counters.c \
       $(SRC_DIR)/workers.c \
       $(SRC_DIR)/timing.c \
       $(SRC_DIR)/output.c

# Object files
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
OBJS_DEBUG = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%-debug.o,$(SRCS))
OBJS_PERF = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%-perf.o,$(SRCS))

# Targets
TARGET = $(BUILD_DIR)/cache_benchmark
TARGET_DEBUG = $(BUILD_DIR)/cache_benchmark_debug
TARGET_PERF = $(BUILD_DIR)/cache_benchmark_perf

# Configuration variables
THREADS ?= 4
ITERATIONS ?= 50000000

.PHONY: all clean build debug perf run test help sysinfo

# Default target
all: build

help:
	@echo "Cache Behavior Microbenchmark Suite (Modular C)"
	@echo "================================================"
	@echo ""
	@echo "Targets:"
	@echo "  make build      - Build release version"
	@echo "  make debug      - Build with debug symbols"
	@echo "  make perf       - Build for profiling + run with perf"
	@echo "  make run        - Run benchmark"
	@echo "  make test       - Quick test run"
	@echo "  make clean      - Remove build artifacts"
	@echo "  make sysinfo    - Show system information"
	@echo ""
	@echo "Configuration:"
	@echo "  THREADS=N       - Number of threads (default: 4)"
	@echo "  ITERATIONS=N    - Iterations per thread (default: 50000000)"
	@echo ""
	@echo "Project structure:"
	@echo "  include/        - Header files"
	@echo "  src/            - Source files"
	@echo "  build/          - Compiled binaries"
	@echo "  results/        - Benchmark output"

# Create directories
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(RESULTS_DIR):
	mkdir -p $(RESULTS_DIR)


build: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(RELEASE_FLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Built: $@"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(RELEASE_FLAGS) -c -o $@ $<

debug: $(TARGET_DEBUG)

$(TARGET_DEBUG): $(OBJS_DEBUG)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Built (debug): $@"

$(OBJ_DIR)/%-debug.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(DEBUG_FLAGS) -c -o $@ $<


build_perf: $(TARGET_PERF)

$(TARGET_PERF): $(OBJS_PERF)
	$(CC) $(CFLAGS) $(PERF_FLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Built (perf): $@"

$(OBJ_DIR)/%-perf.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(PERF_FLAGS) -c -o $@ $<

run: build | $(RESULTS_DIR)
	./$(TARGET) -t $(THREADS) -i $(ITERATIONS) -v -o $(RESULTS_DIR)/results.csv

perf: build_perf | $(RESULTS_DIR)
	@chmod +x scripts/run_perf_benchmark.sh
	./scripts/run_perf_benchmark.sh $(TARGET_PERF) $(RESULTS_DIR) $(THREADS) $(ITERATIONS)

test: build
	./$(TARGET) -t 4 -i 10000000


clean:
	rm -rf $(BUILD_DIR) $(RESULTS_DIR)
	@echo "Cleaned"

sysinfo:
	@echo "System Information"
	@echo "=================="
	@echo "Compiler: $$($(CC) --version | head -1)"
	@echo "CPU: $$(grep 'model name' /proc/cpuinfo 2>/dev/null | head -1 | cut -d: -f2 | xargs || echo 'Unknown')"
	@echo "Cores: $$(nproc)"
	@echo "Cache Line Size: $$(getconf LEVEL1_DCACHE_LINESIZE 2>/dev/null || echo '64 (assumed)') bytes"
	@echo "L1 Data Cache: $$(getconf LEVEL1_DCACHE_SIZE 2>/dev/null || echo 'Unknown') bytes"
	@echo "L2 Cache: $$(getconf LEVEL2_CACHE_SIZE 2>/dev/null || echo 'Unknown') bytes"
	@echo "L3 Cache: $$(getconf LEVEL3_CACHE_SIZE 2>/dev/null || echo 'Unknown') bytes"

# Show module dependencies
deps:
	@echo "Module Dependencies:"
	@echo "  main.c      -> common.h, benchmark.h, output.h"
	@echo "  benchmark.c -> common.h, counters.h, workers.h, timing.h"
	@echo "  workers.c   -> workers.h, counters.h, timing.h"
	@echo "  counters.c  -> counters.h"
	@echo "  output.c    -> output.h, counters.h"
	@echo "  timing.c    -> timing.h"