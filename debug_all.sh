#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

TEST_DIR="test"
RESULTS_DIR="test/results"
OUTPUT="$RESULTS_DIR/all_debug.txt"

FILTERS=()
while [ $# -gt 0 ]; do
    case "$1" in
        -o|--output)
            if [ $# -lt 2 ]; then
                echo "ERROR: -o requires an argument" >&2
                exit 1
            fi
            OUTPUT="$2"
            shift 2
            ;;
        -h|--help)
            sed -n '2,20p' "$0" | sed 's/^# \{0,1\}//'
            exit 0
            ;;
        *)
            FILTERS+=("$1")
            shift
            ;;
    esac
done

if [ ! -d "$TEST_DIR" ]; then
    echo "ERROR: test directory not found: $TEST_DIR" >&2
    exit 1
fi

if [ ! -d "$RESULTS_DIR" ]; then
    echo "ERROR: results directory not found: $RESULTS_DIR" >&2
    echo "       Run ./run_tests.sh first." >&2
    exit 1
fi

mkdir -p "$(dirname "$OUTPUT")"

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

# ─── Баннеры ───
banner() {
    local text="$1"
    local inner_width=66
    local padded
    padded="$(printf "%-${inner_width}s" "$text")"
    echo ""
    echo "╔══════════════════════════════════════════════════════════════════╗"
    echo "║ $padded ║"
    echo "╚══════════════════════════════════════════════════════════════════╝"
}

section() {
    local label="$1"
    local width=68
    local line
    line="$(printf '─%.0s' $(seq 1 "$width"))"
    echo "── $label $line" | cut -c1-72
}

# ─── Заголовок файла ───
{
    echo "========================================================================"
    echo " LEXER DEBUG DUMP"
    echo "========================================================================"
    echo " Generated:  $(date '+%Y-%m-%d %H:%M:%S')"
    echo " Working dir: $SCRIPT_DIR"
    echo " Filters:    ${FILTERS[*]:-<none>}"
    echo "========================================================================"
} > "$OUTPUT"

total=0
missing_out=0

shopt -s nullglob
for test_file in "$TEST_DIR"/test_*.txt; do
    name="$(basename "$test_file" .txt)"

    if ! should_run "$name"; then
        continue
    fi

    total=$((total + 1))
    out_file="$RESULTS_DIR/${name}.out"

    banner "$name.txt" >> "$OUTPUT"

    # ── SOURCE ──
    section "SOURCE" >> "$OUTPUT"
    cat "$test_file" >> "$OUTPUT"
    # гарантируем перевод строки перед следующим разделом
    if [ -s "$test_file" ] && [ "$(tail -c1 "$test_file" | wc -l)" -eq 0 ]; then
        echo "" >> "$OUTPUT"
    fi

    # ── PARSED ──
    if [ -f "$out_file" ]; then
        section "PARSED ($out_file)" >> "$OUTPUT"
        cat "$out_file" >> "$OUTPUT"
        if [ -s "$out_file" ] && [ "$(tail -c1 "$out_file" | wc -l)" -eq 0 ]; then
            echo "" >> "$OUTPUT"
        fi
    else
        section "PARSED (MISSING: $out_file)" >> "$OUTPUT"
        echo "!!! No .out file. Run ./run_tests.sh first." >> "$OUTPUT"
        missing_out=$((missing_out + 1))
    fi

    # ── END ──
    section "END OF $name" >> "$OUTPUT"
    echo "" >> "$OUTPUT"
done
shopt -u nullglob

# ─── Футер ───
{
    echo "========================================================================"
    echo " END OF DUMP"
    echo " Tests included:   $total"
    echo " Missing .out:     $missing_out"
    echo " Output file:      $OUTPUT"
    echo "========================================================================"
} >> "$OUTPUT"

# ─── Отчёт ───
echo "=== debug_all.sh ==="
echo "  Tests included:   $total"
echo "  Missing .out:     $missing_out"
echo "  Output file:      $OUTPUT"
echo "  Size:             $(wc -c < "$OUTPUT") bytes, $(wc -l < "$OUTPUT") lines"

if [ "$missing_out" -gt 0 ]; then
    echo ""
    echo "WARNING: $missing_out test(s) have no .out file. Run ./run_tests.sh first."
    exit 2
fi