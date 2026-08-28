#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SOUFFLE="${SOUFFLE:-$ROOT/build/src/souffle}"
WORK="${WORK:-/tmp/mst-join-order-bench}"
FACTS="$ROOT/tests/mst_join_order_bench/facts"
ORIGINAL="$ROOT/tests/mst_join_order_bench/mst_join_order_bench.dl"
SWAPPED="$ROOT/tests/mst_join_order_bench/mst_join_order_bench_swapped.dl"

rm -rf "$WORK"
mkdir -p \
    "$WORK/out-no-mst" \
    "$WORK/out-mst-default" \
    "$WORK/out-mst-naive" \
    "$WORK/out-mst-swapped"

for relation in Demand Small Edge Extra; do
    if [[ ! -f "$FACTS/$relation.facts" ]]; then
        echo "Missing input file: $FACTS/$relation.facts" >&2
        exit 1
    fi
done

echo "== Input tuple counts =="
wc -l "$FACTS/Demand.facts" "$FACTS/Small.facts" "$FACTS/Edge.facts" "$FACTS/Extra.facts"

echo
echo "== RAM join order: no MST =="
"$SOUFFLE" \
    -F "$FACTS" \
    -D "$WORK/out-no-mst" \
    --show=transformed-ram \
    "$ORIGINAL" 2>&1 |
    sed -n '/SUBROUTINE R$/,/END SUBROUTINE/p'

echo
echo "== RAM join order: MST default =="
"$SOUFFLE" \
    -m '*' \
    -F "$FACTS" \
    -D "$WORK/out-mst-default" \
    --show=transformed-ram \
    "$ORIGINAL" 2>&1 |
    sed -n \
        -e '/SUBROUTINE @magic.Big.{bb}/,/END SUBROUTINE/p' \
        -e '/SUBROUTINE R.{bf}/,/END SUBROUTINE/p'

echo
echo "== RAM join order: MST with RamSIPS:naive =="
"$SOUFFLE" \
    -m '*' \
    -P RamSIPS:naive \
    -F "$FACTS" \
    -D "$WORK/out-mst-naive" \
    --show=transformed-ram \
    "$ORIGINAL" 2>&1 |
    sed -n \
        -e '/SUBROUTINE @magic.Big.{bb}/,/END SUBROUTINE/p' \
        -e '/SUBROUTINE R.{bf}/,/END SUBROUTINE/p'

echo
echo "== Timing =="
time_case() {
    local label="$1"
    shift

    "$@" >/dev/null
    /usr/bin/time -f "$label elapsed=%e rss=%M KB" "$@" >/dev/null
}

time_case no-mst \
    "$SOUFFLE" \
    -F "$FACTS" \
    -D "$WORK/out-no-mst" \
    "$ORIGINAL"

time_case mst-default \
    "$SOUFFLE" \
    -m '*' \
    -F "$FACTS" \
    -D "$WORK/out-mst-default" \
    "$ORIGINAL"

time_case mst-naive \
    "$SOUFFLE" \
    -m '*' \
    -P RamSIPS:naive \
    -F "$FACTS" \
    -D "$WORK/out-mst-naive" \
    "$ORIGINAL"

time_case mst-swapped \
    "$SOUFFLE" \
    -m '*' \
    -F "$FACTS" \
    -D "$WORK/out-mst-swapped" \
    "$SWAPPED"

echo
echo "== Profile: MST default =="
"$SOUFFLE" \
    -m '*' \
    -p "$WORK/mst-default.profile" \
    --emit-statistics \
    -F "$FACTS" \
    -D "$WORK/out-mst-default" \
    "$ORIGINAL" >/dev/null
grep -n -A 32 '"@magic.Big.{bb}"' "$WORK/mst-default.profile" | sed -n '1,36p'

echo
echo "== Query output row counts =="
wc -l \
    "$WORK/out-no-mst/Query.csv" \
    "$WORK/out-mst-default/Query.csv" \
    "$WORK/out-mst-naive/Query.csv" \
    "$WORK/out-mst-swapped/Query.csv"
