set -e

BENCHMARK_BIN="${1:-./build/cache_benchmark_perf}"
OUTPUT_DIR="${2:-./results}"
THREADS="${3:-4}"
ITERATIONS="${4:-50000000}"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${BLUE}╔══════════════════════════════════════════════════════════════╗${NC}"
echo -e "${BLUE}║        Cache Benchmark with Performance Counters             ║${NC}"
echo -e "${BLUE}╚══════════════════════════════════════════════════════════════╝${NC}"

mkdir -p "$OUTPUT_DIR"

# Check perf availability
if ! command -v perf &> /dev/null; then
    echo -e "${YELLOW}Warning: 'perf' not found. Running without hardware counters.${NC}"
    echo -e "${YELLOW}Install: sudo apt-get install linux-tools-common linux-tools-generic${NC}"
    PERF_AVAILABLE=false
else
    PERF_AVAILABLE=true
    echo -e "${GREEN}✓ perf is available${NC}"
fi

if [ ! -x "$BENCHMARK_BIN" ]; then
    echo -e "${RED}Error: Binary not found: $BENCHMARK_BIN${NC}"
    echo -e "${YELLOW}Build with: make build_perf${NC}"
    exit 1
fi

echo -e "\n${GREEN}Configuration:${NC}"
echo "  Binary: $BENCHMARK_BIN"
echo "  Output: $OUTPUT_DIR"
echo "  Threads: $THREADS"
echo "  Iterations: $ITERATIONS"

TIMESTAMP=$(date +%Y%m%d_%H%M%S)

# Run timing-only benchmark
echo -e "\n${YELLOW}=== Running Benchmark (Timing Only) ===${NC}"
"$BENCHMARK_BIN" -t "$THREADS" -i "$ITERATIONS" -o "$OUTPUT_DIR/results_${TIMESTAMP}.csv" -v

# Run with perf if available
if [ "$PERF_AVAILABLE" = true ]; then
    echo -e "\n${YELLOW}=== Running with perf stat ===${NC}"
    
    PERF_OUTPUT="$OUTPUT_DIR/perf_stat_${TIMESTAMP}.txt"
    
    # Try comprehensive events first, fall back to basic events
    perf stat -e cycles,instructions,cache-references,cache-misses,L1-dcache-loads,L1-dcache-load-misses \
        -o "$PERF_OUTPUT" \
        "$BENCHMARK_BIN" -t "$THREADS" -i "$ITERATIONS" -o /dev/null 2>&1 || \
    perf stat -e cycles,instructions,cache-references,cache-misses \
        -o "$PERF_OUTPUT" \
        "$BENCHMARK_BIN" -t "$THREADS" -i "$ITERATIONS" -o /dev/null 2>&1 || \
    echo -e "${YELLOW}perf stat failed - may need: sudo sysctl kernel.perf_event_paranoid=-1${NC}"
    
    if [ -f "$PERF_OUTPUT" ]; then
        echo -e "\n${GREEN}Perf Statistics:${NC}"
        cat "$PERF_OUTPUT"
    fi
fi

# Generate markdown report
REPORT_FILE="$OUTPUT_DIR/report_${TIMESTAMP}.md"
cat > "$REPORT_FILE" << EOF
# Cache Benchmark Report

**Generated:** $(date)
**System:** $(uname -a)
**CPU:** $(grep "model name" /proc/cpuinfo 2>/dev/null | head -1 | cut -d: -f2 | xargs || echo "Unknown")
**Cores:** $(nproc)

## Configuration
- Threads: $THREADS
- Iterations per thread: $ITERATIONS
- Cache line size: 64 bytes (assumed)

## Results
See \`results_${TIMESTAMP}.csv\` for detailed data.

## Understanding False Sharing

False sharing occurs when threads on different CPU cores modify variables 
that share a cache line. The cache coherence protocol (MESI) forces 
invalidation of the entire cache line, causing expensive memory traffic.

### Solution
Use \`alignas(64)\` to place each counter on its own cache line:

\`\`\`c
typedef struct {
    alignas(64) uint64_t value;
    char padding[64 - sizeof(uint64_t)];
} AlignedCounter;
\`\`\`
EOF

echo -e "\n${BLUE}╔══════════════════════════════════════════════════════════════╗${NC}"
echo -e "${BLUE}║                       Output Files                           ║${NC}"
echo -e "${BLUE}╚══════════════════════════════════════════════════════════════╝${NC}"
echo -e "  ${GREEN}•${NC} Results: $OUTPUT_DIR/results_${TIMESTAMP}.csv"
[ "$PERF_AVAILABLE" = true ] && [ -f "$PERF_OUTPUT" ] && echo -e "  ${GREEN}•${NC} Perf:    $PERF_OUTPUT"
echo -e "  ${GREEN}•${NC} Report:  $REPORT_FILE"