# FullPivHouseholderQR vs. ColPivHouseholderQR

Zunni Abbasi

## Setup

I compared Eigen's column-pivoted and full-pivoted QR solvers on five rectangular matrices. Column pivoting rearranges columns, while full pivoting also uses row interchanges. I wanted to see how this affected runtime and how well each solution fit the equations.

The first four matrices have random entries and different shapes. For the last test, I made two columns almost identical: the last column equals the first plus 10^-8 times another random column. This makes the matrix close to rank-deficient, although it is still full rank.

For each matrix, I generated a vector x and calculated b = Ax. Both methods received the same A and b and solved the original system directly. I used seed 42, double precision, and a rank threshold of 10^-12. After one warm-up, I averaged five runs of each method. Runtime includes factorization and solving together.

I measured relative residual as norm(Ax - b) / norm(b). This checks whether the computed answer fits the equations. It also works for wide matrices, where several different answers can satisfy the same equations.

## Results

Times below are in milliseconds. The raw output is in [results.csv](../implementations/fullpivhouseholderqr_vs_colpivhouseholderqr/results/results.csv).

| Test | Shape | Column time | Full time | Column residual | Full residual |
| --- | --- | ---: | ---: | ---: | ---: |
| Tall | 300 x 30 | 0.1456 | 0.2546 | 3.74e-16 | 3.06e-16 |
| Wide | 30 x 300 | 0.2331 | 0.2750 | 4.31e-16 | 7.05e-16 |
| Very tall | 1500 x 30 | 0.7942 | 0.9581 | 3.86e-16 | 3.48e-16 |
| Very wide | 30 x 1500 | 0.9920 | 1.0711 | 5.07e-16 | 8.66e-16 |
| Nearly dependent columns | 300 x 30 | 0.0792 | 0.1269 | 3.43e-16 | 3.96e-16 |

Column pivoting was faster in all five tests in this run. Both methods returned relative residuals below 10^-15 and estimated rank 30 for every matrix.

For these tests, column pivoting usually took less time while fitting the equations about as well as full pivoting. I would start with column pivoting for similar problems, then test the alternatives if the application needs more careful rank detection.

This is a small comparison: one random matrix per case and five timing runs on one machine. Small timing differences may be noise. The nearly dependent case does not establish which method detects rank more reliably. Also, a small residual does not guarantee an accurate solution vector for an ill-conditioned matrix; this experiment does not measure forward error or prove either method is more stable.

## Run

The recorded run used AppleClang 16.0.0, C++23, a CMake Release build, and one Eigen thread on an Apple Silicon Mac. The build used the macOS 15.2 SDK. Eigen was the repo submodule at commit `e4c4f9d918449b4a12c88b1d7fc6d9e5f70d92ec`. Timings will vary between runs and machines.

From the repository root:

```sh
git submodule update --init --recursive
cd implementations/fullpivhouseholderqr_vs_colpivhouseholderqr
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/fullpivhouseholderqr_vs_colpivhouseholderqr
```

## References

- [Eigen decomposition catalogue](https://libeigen.gitlab.io/eigen/docs-master/group__TopicLinearAlgebraDecompositions.html)
- [ColPivHouseholderQR](https://libeigen.gitlab.io/eigen/docs-master/classEigen_1_1ColPivHouseholderQR.html)
- [FullPivHouseholderQR](https://libeigen.gitlab.io/eigen/docs-master/classEigen_1_1FullPivHouseholderQR.html)
