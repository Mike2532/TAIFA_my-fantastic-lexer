#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

BUILD_DIR="build"
RESULTS_DIR="test/results"
TEST_DIR="test"
BIN=""

echo "=== Building lexer ==="
mkdir -p "$BUILD_DIR"

if [ -f "CMakeLists.txt" ] && command -v cmake >/dev/null 2>&1; then
    echo "  Using CMake..."
    cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release > /dev/null
    cmake --build "$BUILD_DIR" --parallel
else
    echo "  Using g++ directly..."
    BIN="$BUILD_DIR/lexer"
    g++ -std=c++20 -O2 -I src main.cpp -o "$BIN"
fi

find_executable() {
    local dir="$1"
    local pattern="$2"
    find "$dir" -maxdepth 3 -type f -name "$pattern" 2>/dev/null | while read -r f; do
        if [ -x "$f" ]; then
            echo "$f"
            break
        fi
    done | head -n1
}

if [ -z "$BIN" ] && command -v cmake >/dev/null 2>&1 && [ -d "$BUILD_DIR" ]; then
    BIN="$(find_executable "$BUILD_DIR" "*lexer*")"
fi

if [ -z "${BIN:-}" ] || [ ! -x "$BIN" ]; then
    echo "ERROR: could not locate lexer binary in $BUILD_DIR" >&2
    exit 1
fi

echo "  Binary: $BIN"

mkdir -p "$RESULTS_DIR"
rm -f "$RESULTS_DIR"/*.out "$RESULTS_DIR"/summary.txt 2>/dev/null || true

FILTERS=("$@")

should_run() {
    local name="$1"
    if [ ${#FILTERS[@]} -eq 0 ]; then
        return 0
    fi
    for f in "${FILTERS[@]}"; do
        if [[ "$name" == *"$f"* ]]; then
            return 0
        fi
    done
    return 1
}

echo ""
echo "=== Running tests ==="

total=0
ok=0
crashed=0
total_errors=0
skipped=0

shopt -s nullglob
for test_file in "$TEST_DIR"/test_*.txt; do
    name="$(basename "$test_file" .txt)"

    if ! should_run "$name"; then
        skipped=$((skipped + 1))
        continue
    fi

    out="$RESULTS_DIR/${name}.out"
    total=$((total + 1))

    if "$BIN" "$test_file" > "$out" 2>&1; then
        ok=$((ok + 1))
        status="OK"
    else
        ec=$?
        crashed=$((crashed + 1))
        status="CRASH(exit=$ec)"
    fi

    errors=$(grep -c "ERROR" "$out" 2>/dev/null) || errors=0
    total_errors=$((total_errors + errors))
    printf "  [%-16s] %-30s  ERROR tokens: %d\n" "$status" "$name" "$errors"
done
shopt -u nullglob

echo ""
echo "=== Summary ==="
{
    echo "Tests run:           $total"
    echo "Successful:          $ok"
    echo "Crashed:             $crashed"
    echo "Skipped (filtered):  $skipped"
    echo "Total ERROR tokens:  $total_errors"
} | tee "$RESULTS_DIR/summary.txt"

echo ""
echo "Outputs saved to: $RESULTS_DIR/"
echo "  <name>.out      — полный вывод лексера по каждому файлу"
echo "  summary.txt     — сводка"