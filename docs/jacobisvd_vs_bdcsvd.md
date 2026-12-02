# JacobiSVD versus BDCSVD for tall matrices

## Findings and recommendation

**BDCSVD was faster for every tested dense tall matrix with 32–256 columns**.
These results support using BDCSVD for this range. For narrower matrices,
the choice depended on aspect
ratio, requested output, and switch size. Computing singular values alone avoided
the additional cost of producing vectors.

## Crossover results

Eigen uses 16 as its default switch size. BDCSVD calls JacobiSVD when
`columns < switch_size`, which explains their similar times below 16 columns.
The sweep tested `setSwitchSize(3)`, `8`, `16`, and `32` to measure the effect
of changing this threshold. Three is the minimum supported setting.
The switch also controls recursive JacobiSVD subproblems.

| Rows per column | Thin U/V: sustained BDCSVD win from | Values only: sustained BDCSVD win from |
| ---: | --- | --- |
| 10 | 8 columns, switch 8 | 11 columns, switch 8 |
| 100 | 5 columns, switch 3 | 20 columns, switch 8 |
| 1000 | 3 columns, switch 3 | 20 columns, switch 8 |

A sustained win required **at least 5% lower median time in every process run**,
at that width and every later sampled width through 64. The sweep covered every
width from 3–32, followed by 40, 48, and 64. Smaller differences were treated as
inconclusive. Confidence intervals were not calculated.

The faster method sometimes changed at nearby column counts. For 10:1 matrices
with thin vectors, JacobiSVD was faster than active BDCSVD at 3–6 columns and
7 was inconclusive.
For values only, BDCSVD with switch 8 was faster at 9 columns, but its margin
at 10 was inconclusive. At 1000:1, JacobiSVD was faster than active BDCSVD at
9–15 columns, while 16–19 gave mixed results.

**Switch 8 is a useful starting point for tall inputs with at least eight
columns**, alongside the default of 16. Switch 3 is also worth testing for fewer
columns when thin vectors are required and the aspect ratio is high. At
3000 × 3, thin-vector times were 0.027083 ms for JacobiSVD and 0.023625 ms for
BDCSVD with switch 3, a 1.146× speedup. The best setting should be checked
against the application's own matrices.
The [full crossover tables](../implementations/jacobisvd_vs_bdcsvd/results/svd_crossover/summary.md)
include each setting's times, paired speedup ranges, and fallback status.

## Default-switch results

This comparison used switch 16. Across the tested 32–256-column shapes, speedups
were **1.42–24.38× for values only** and **2.33–16.20× for thin vectors**.
At 25,600 × 256 with thin vectors, runtime fell from 2,551.4 ms to 269.7 ms,
a **9.46× speedup**. Eight-column cases were essentially tied because of fallback.

Times below are medians of the three per-run medians. Speedup is JacobiSVD time
divided by BDCSVD time. The range spans the three paired per-run ratios.

Mode: `values`. All times in milliseconds.

| Rows × columns | Ratio | JacobiSVD | BDCSVD | Speedup J/B | Per-run speedup range |
| --- | ---: | ---: | ---: | ---: | ---: |
| 80 × 8 | 10:1 | 0.0070 | 0.0070 | 1.00× | 1.00–1.01× |
| 800 × 8 | 100:1 | 0.0174 | 0.0175 | 0.99× | 0.99–1.00× |
| 8,000 × 8 | 1000:1 | 0.1277 | 0.1278 | 1.00× | 1.00–1.00× |
| 320 × 32 | 10:1 | 0.2305 | 0.1275 | 1.81× | 1.76–1.88× |
| 3,200 × 32 | 100:1 | 0.6788 | 0.4756 | 1.43× | 1.40–1.45× |
| 32,000 × 32 | 1000:1 | 6.2462 | 4.3871 | 1.42× | 1.42–1.45× |
| 1,280 × 128 | 10:1 | 10.3903 | 2.4774 | 4.19× | 4.15–4.21× |
| 12,800 × 128 | 100:1 | 36.8481 | 16.1246 | 2.29× | 2.29–2.33× |
| 2,560 × 256 | 10:1 | 348.4483 | 14.2931 | 24.38× | 23.85–24.49× |
| 25,600 × 256 | 100:1 | 591.6495 | 110.6546 | 5.35× | 5.30–5.43× |

Mode: `thin_uv`. All times in milliseconds.

| Rows × columns | Ratio | JacobiSVD | BDCSVD | Speedup J/B | Per-run speedup range |
| --- | ---: | ---: | ---: | ---: | ---: |
| 80 × 8 | 10:1 | 0.0114 | 0.0115 | 0.99× | 0.99–0.99× |
| 800 × 8 | 100:1 | 0.0505 | 0.0512 | 0.98× | 0.98–0.99× |
| 8,000 × 8 | 1000:1 | 0.5250 | 0.5222 | 1.01× | 0.99–1.01× |
| 320 × 32 | 10:1 | 0.5035 | 0.2165 | 2.33× | 2.27–2.40× |
| 3,200 × 32 | 100:1 | 3.9417 | 1.3966 | 2.82× | 2.81–2.93× |
| 32,000 × 32 | 1000:1 | 43.0666 | 14.4123 | 2.99× | 2.88–2.99× |
| 1,280 × 128 | 10:1 | 38.8079 | 5.0322 | 7.71× | 7.53–7.83× |
| 12,800 × 128 | 100:1 | 264.2298 | 37.4527 | 7.06× | 7.04–7.22× |
| 2,560 × 256 | 10:1 | 510.4161 | 31.5147 | 16.20× | 15.97–16.68× |
| 25,600 × 256 | 100:1 | 2551.4353 | 269.6655 | 9.46× | 9.46–9.48× |

## Machine and methodology

Measured December 2, 2026:

| Item | Configuration |
| --- | --- |
| Hardware | Apple M3 Pro (Mac15,6), arm64, 18 GiB RAM |
| CPU cores | 5 performance and 6 efficiency |
| OS | macOS 27.0.1, build 26A434 |
| Compiler | Apple Clang 21.0.0 (`clang-2100.4.1.1`), `/usr/bin/c++` |
| Build | CMake 4.3.1, C++23 Release, `-O3 -DNDEBUG` |
| Optimization settings | No fast-math or explicit CPU tuning |
| Eigen | `5.0.1-dev+master`, commit `e4c4f9d918449b4a12c88b1d7fc6d9e5f70d92ec` |
| Execution | Single-threaded native Eigen kernels with `EIGEN_DONT_PARALLELIZE`, no external BLAS/LAPACK |

Both studies used column-major `MatrixXd` inputs with pseudorandom `double`
entries in [-1, 1), generated by `std::mt19937_64` with an explicit 53-bit
conversion. Each method received the same input for each shape and run. Matrix seeds are
`process_seed + rows * 1009 + cols` and are recorded in the CSVs.

| Study | Coverage | Warmups / timed calls per case per run | Process seeds | Total timings |
| --- | --- | --- | --- | ---: |
| Default switch | 10 shapes with 8, 32, 128, or 256 columns and aspect ratios of 10–1000 | 2 / 9 | 20261202–20261204 | 1,080 |
| Crossover | 99 shapes across 33 widths and aspect ratios of 10, 100, and 1000, comparing four switches with JacobiSVD | 3 / 15 | 20261212–20261214 | 44,550 |

Each study measured both values only and `ComputeThinU | ComputeThinV`.
`std::chrono::steady_clock` timed each `compute()` call. Storage was reused.
Generation, initialization, switch setting, validation, and printing were excluded
from timing. Method order alternated or rotated, while shapes and modes used a
fixed order. Repetitions reused one matrix per run, with three independent input
seeds for each shape. Core placement, CPU frequency, and background activity
were not controlled.

All accuracy checks passed at tolerance `1e-10`. Every call was checked for
convergence and finite singular values. Final results were checked for relative
singular-value agreement, relative reconstruction, and U/V orthogonality. Across both studies,
maximum errors were `4.09e-14`, `8.87e-14`, and `8.27e-13`, respectively.
Vector errors were checked only in thin mode. Accuracy for very small singular
values in ill-conditioned matrices was not tested.

These measurements used dense real matrices after warmup. Sparse,
wide, rank-deficient, deliberately ill-conditioned, complex, and full-vector
workloads were not tested. The timings included each method's QR preprocessing
and diagonalization.

## Reproduce

From the repository root, with Eigen initialized and C++23 `<print>` support:

```sh
svd_project=implementations/jacobisvd_vs_bdcsvd
cmake -S "$svd_project" -B "$svd_project/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$svd_project/build" -j 2
mkdir -p /tmp/eigenmetrics-default /tmp/eigenmetrics-crossover

for seed in 20261202 20261203 20261204
do
  "$svd_project/build/jacobisvd_vs_bdcsvd" --seed "$seed" --repetitions 9 --warmups 2 \
    > "/tmp/eigenmetrics-default/${seed}.csv" 2> "/tmp/eigenmetrics-default/${seed}.log"
done
for seed in 20261212 20261213 20261214
do
  "$svd_project/build/jacobisvd_vs_bdcsvd" --sweep --seed "$seed" --repetitions 15 --warmups 3 \
    > "/tmp/eigenmetrics-crossover/${seed}.csv" 2> "/tmp/eigenmetrics-crossover/${seed}.log"
done
"$svd_project/build/svd_summary" /tmp/eigenmetrics-default/*.csv
"$svd_project/build/svd_summary" /tmp/eigenmetrics-crossover/*.csv

"$svd_project/build/svd_summary" "$svd_project"/results/tall_svd/run_*.csv
"$svd_project/build/svd_summary" "$svd_project"/results/svd_crossover/run_*.csv
```

The [results index](../implementations/jacobisvd_vs_bdcsvd/results/README.md)
links all recorded CSVs and logs. Both the
[benchmark](../implementations/jacobisvd_vs_bdcsvd/src/main.cpp) and
[summarizer](../implementations/jacobisvd_vs_bdcsvd/src/summarize.cpp) use C++23.
