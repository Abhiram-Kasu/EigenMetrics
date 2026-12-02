# FullPivLU vs. CompleteOrthogonalDecomposition

Tavian Cieslar

## Overview

The goal of this experiment was to determine when FullPivLU or CompleteOrthogonalDecomposition (COD) would be the better choice for solving a linear system in Eigen.

FullPivLU uses LU factorization with row and column pivoting. COD uses orthogonal transformations and has the additional ability to compute minimum-norm least-squares solutions. I was particularly interested in how this difference would affect their performance on systems with more unknowns than equations.

## Experimental Method

To maintain consistency with the other decomposition comparisons in this project, I tested five matrices:

- Tall: 300 x 30
- Wide: 30 x 300
- Very tall: 1500 x 30
- Very wide: 30 x 1500
- Nearly dependent columns: 300 x 30

Each system was constructed by generating a random matrix A and vector x, then calculating b = Ax. This ensured that every system had at least one valid solution. For the nearly dependent case, two columns were made almost identical using a perturbation of 10^-8.

Both decompositions were evaluated using four metrics:

- **Runtime:** Time required to compute the decomposition and solve the system.
- **Relative residual:** norm(Ax - b) / norm(b).
- **Estimated rank:** Number of numerically independent rows or columns.
- **Solution norm:** Euclidean norm of the computed solution vector.

The experiment used double precision, a random seed of 42, and a rank threshold of 10^-12. Each decomposition was run once before timing, followed by five timed repetitions.

## Benchmark Results

The complete benchmark output is available in [results.csv](../implementations/fullpivlu_vs_completeorthogonaldecomposition/results/results.csv).

### Runtime

| Matrix | FullPivLU (ms) | COD (ms) | Faster method |
| --- | ---: | ---: | --- |
| Tall | 0.1902 | 0.1495 | COD |
| Wide | 0.2612 | 0.5024 | FullPivLU |
| Very tall | 1.3593 | 0.7783 | COD |
| Very wide | 1.1935 | 2.9124 | FullPivLU |
| Nearly dependent | 0.1321 | 0.1047 | COD |

The relative performance of the two decompositions depended on the shape of the matrix. COD was faster for all tested tall matrices, while FullPivLU performed better on wide matrices. For the very wide matrix, FullPivLU was approximately 2.44 times faster than COD.

### Relative Residual and Rank

| Matrix | FullPivLU residual | COD residual |
| --- | ---: | ---: |
| Tall | 9.18e-16 | 3.24e-16 |
| Wide | 7.01e-16 | 3.86e-16 |
| Very tall | 5.36e-16 | 3.40e-16 |
| Very wide | 7.94e-16 | 4.32e-16 |
| Nearly dependent | 7.61e-16 | 3.31e-16 |

Both decompositions produced relative residuals below 10^-15. Although COD consistently had a smaller residual, the difference was relatively insignificant for these particular systems.

Both methods also estimated the rank of every matrix to be 30, including the nearly dependent matrix.

### Solution Norm

| Matrix | FullPivLU norm | COD norm |
| --- | ---: | ---: |
| Tall | 3.1674 | 3.1674 |
| Wide | 17.2175 | 3.4740 |
| Very tall | 3.3820 | 3.3820 |
| Very wide | 52.5631 | 3.4498 |
| Nearly dependent | 3.1719 | 3.1719 |

The solution norm showed the most substantial difference between the two decompositions.

Since the wide matrices have more unknowns than equations, there are infinitely many solutions that satisfy the system. FullPivLU finds a valid solution, whereas COD finds a minimum-norm solution.

For the 30 x 300 matrix, COD reduced the solution norm by approximately 80%. For the 30 x 1500 matrix, the reduction was approximately 93%. This demonstrates that two solutions can have similarly small residuals while differing considerably in magnitude.

## Conclusion

Neither decomposition was better in every category. For the tested wide matrices, FullPivLU offered faster computation, but COD produced significantly smaller solution norms. COD also performed better in terms of runtime on the tested tall matrices.

I would consider FullPivLU when solving consistent wide systems where any valid solution is acceptable and runtime is important. However, if the application requires a minimum-norm solution, COD would be the better choice.

These results are limited to five matrices and five timing repetitions per method. Since every tested system was consistent and full rank, the experiment does not evaluate performance on inconsistent or exactly rank-deficient systems. Additionally, a small residual does not necessarily indicate a small error in the computed solution.

## Reproducing the Experiment

The benchmark was compiled using GCC 9.4.0 with C++17 in WSL. CMake was configured in Release mode, and Eigen was restricted to one thread.

Eigen submodule commit: `e4c4f9d918449b4a12c88b1d7fc6d9e5f70d92ec`

From the repository root:

```sh
git submodule update --init --recursive
cd implementations/fullpivlu_vs_completeorthogonaldecomposition
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/fullpivlu_vs_completeorthogonaldecomposition
```

## References

- [Eigen Linear Algebra Decompositions](https://libeigen.gitlab.io/eigen/docs-master/group__TopicLinearAlgebraDecompositions.html)
- [Eigen FullPivLU Documentation](https://libeigen.gitlab.io/eigen/docs-master/classEigen_1_1FullPivLU.html)
- [Eigen CompleteOrthogonalDecomposition Documentation](https://libeigen.gitlab.io/eigen/docs-master/classEigen_1_1CompleteOrthogonalDecomposition.html)
