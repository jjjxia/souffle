# MST join-order benchmark

This manual benchmark demonstrates that magic-set adornment can turn a
reasonable source join order into an expensive magic relation.

The checked-in facts contain `2000` tuples in each non-empty input relation.

Run the complete experiment from the repository root:

```bash
tests/mst_join_order_bench/run.sh
```

The script prints the relevant RAM join orders, timings, peak RSS, the profile
entry for `@magic.Big.{bb}`, and the final query row counts.

## Manual commands

Run the following commands from the repository root.

```bash
mkdir -p \
  /tmp/mst-join-order-bench/out-no-mst \
  /tmp/mst-join-order-bench/out-mst-default \
  /tmp/mst-join-order-bench/out-mst-naive \
  /tmp/mst-join-order-bench/out-mst-swapped
```

Print the transformed AST with `Small` before `Big`:

```bash
build/src/souffle \
  -m '*' \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-default \
  --show=transformed-ast \
  tests/mst_join_order_bench/mst_join_order_bench.dl
```

Print the transformed AST with `Big` before `Small`:

```bash
build/src/souffle \
  -m '*' \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-swapped \
  --show=transformed-ast \
  tests/mst_join_order_bench/mst_join_order_bench_swapped.dl
```

Print the RAM join order without MST:

```bash
build/src/souffle \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-no-mst \
  --show=transformed-ram \
  tests/mst_join_order_bench/mst_join_order_bench.dl \
  2>&1 | sed -n '/SUBROUTINE R$/,/END SUBROUTINE/p'
```

Print the generated Cartesian-product magic relation and the refined RAM join
order with MST:

```bash
build/src/souffle \
  -m '*' \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-default \
  --show=transformed-ram \
  tests/mst_join_order_bench/mst_join_order_bench.dl \
  2>&1 | sed -n \
    -e '/SUBROUTINE @magic.Big.{bb}/,/END SUBROUTINE/p' \
    -e '/SUBROUTINE R.{bf}/,/END SUBROUTINE/p'
```

Print the refined RAM join order when `RamSIPS:naive` is used:

```bash
build/src/souffle \
  -m '*' \
  -P RamSIPS:naive \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-naive \
  --show=transformed-ram \
  tests/mst_join_order_bench/mst_join_order_bench.dl \
  2>&1 | sed -n \
    -e '/SUBROUTINE @magic.Big.{bb}/,/END SUBROUTINE/p' \
    -e '/SUBROUTINE R.{bf}/,/END SUBROUTINE/p'
```

Compare timings:

```bash
/usr/bin/time -f 'no-mst elapsed=%e rss=%M' \
  build/src/souffle \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-no-mst \
  tests/mst_join_order_bench/mst_join_order_bench.dl

/usr/bin/time -f 'mst-default elapsed=%e rss=%M' \
  build/src/souffle \
  -m '*' \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-default \
  tests/mst_join_order_bench/mst_join_order_bench.dl

/usr/bin/time -f 'mst-naive elapsed=%e rss=%M' \
  build/src/souffle \
  -m '*' \
  -P RamSIPS:naive \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-naive \
  tests/mst_join_order_bench/mst_join_order_bench.dl

/usr/bin/time -f 'mst-swapped elapsed=%e rss=%M' \
  build/src/souffle \
  -m '*' \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-swapped \
  tests/mst_join_order_bench/mst_join_order_bench_swapped.dl
```

Generate a profile for the expensive MST case:

```bash
build/src/souffle \
  -m '*' \
  -p /tmp/mst-join-order-bench/mst-default.profile \
  --emit-statistics \
  -F tests/mst_join_order_bench/facts \
  -D /tmp/mst-join-order-bench/out-mst-default \
  tests/mst_join_order_bench/mst_join_order_bench.dl

grep -n -A 32 '"@magic.Big.{bb}"' \
  /tmp/mst-join-order-bench/mst-default.profile
```

The original rule is:

```souffle
R(x, z) :- Small(z), Big(x, z).
```

With MST enabled, the generated program includes:

```souffle
@magic.Big.{bb}(x,z) :-
    Demand(x),
    Small(z).
```

With the checked-in facts, this magic relation contains `4,000,000` tuples. The
swapped variant places `Big(x, z)` before `Small(z)` and avoids this Cartesian
product.
