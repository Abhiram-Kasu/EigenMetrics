# Recorded benchmark data

CSV files contain the individual timed decompositions used in the guide.
Matching `.log` files record the compiler, Eigen version, benchmark options,
and completion of every matrix shape. The data comes from actual runs.
summary tables are generated from these files.

| Dataset | Guide | CSV files | Recorded timings |
| --- | --- | --- | ---: |
| Tall matrices, default BDCSVD switch | [Initial comparison](../../../docs/jacobisvd_vs_bdcsvd.md) | [Run 1](tall_svd/run_1.csv), [run 2](tall_svd/run_2.csv), [run 3](tall_svd/run_3.csv) | 1,080 |
| Column-count and switch-size sweep | [Crossover guide](../../../docs/jacobisvd_vs_bdcsvd.md#crossover-results) | [Run 1](svd_crossover/run_1.csv), [run 2](svd_crossover/run_2.csv), [run 3](svd_crossover/run_3.csv) | 44,550 |

Both datasets were measured on an Apple M3 Pro with Apple Clang 21.0.0,
using C++23, Release optimization, and single-threaded native Eigen kernels.
The guide records the complete machine configuration, methodology, input seeds,
accuracy checks, limitations, and commands for reproducing the measurements.

The [crossover summary](svd_crossover/summary.md) includes every tested shape
and switch setting. Regenerate it from the repository root after building:

```sh
implementations/jacobisvd_vs_bdcsvd/build/svd_summary \
  implementations/jacobisvd_vs_bdcsvd/results/svd_crossover/run_*.csv
```

Each CSV has these columns:

| Column | Meaning |
| --- | --- |
| `seed` | Actual seed for this matrix, including its shape offset |
| `rows`, `cols` | Matrix dimensions |
| `mode` | `values` or `thin_uv` |
| `method` | JacobiSVD, default BDCSVD, or `BDCSVD_N` for switch size N |
| `trial` | Timed repetition number within that run and case |
| `time_ms` | `std::chrono::steady_clock` duration of `compute()`, in milliseconds |
| `singular_value_relative_difference` | Final singular-value disagreement with JacobiSVD |
| `reconstruction_relative_error` | Final relative Frobenius reconstruction error |
| `u_orthogonality_error`, `v_orthogonality_error` | Final Frobenius orthogonality errors |

Accuracy results are repeated across each case's timing rows. Vector errors are
`NA` in values-only mode. In the sweep, JacobiSVD's singular-value disagreement
is zero because it is the reference. It does not provide an independent accuracy check.
