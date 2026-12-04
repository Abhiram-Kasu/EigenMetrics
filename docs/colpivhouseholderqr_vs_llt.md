# ColPivHouseholderQR vs. Normal Equations LLT

## 1. Overview

The objective of this experiment is to compare the computational
efficiency, numerical accuracy, and stability of two methods
available in the Eigen C++ library for solving overdetermined
dense linear systems:

- **ColPivHouseholderQR:** Column-Pivoting Householder QR
- **Normal Equations LLT:** Cholesky decomposition applied to
  the normal equations

The goal is to provide guidance on which solver to use depending
on matrix conditioning, dimensions, and the desired balance
between computational speed and numerical accuracy.

---

## 2. Mathematical Background

Both methods solve the least-squares problem:

$$
\min_x \|Ax-b\|_2^2
$$

where $A \in \mathbb{R}^{m \times n}$ and $m > n$.

### 2.1 ColPivHouseholderQR

Column-Pivoting Householder QR decomposes the matrix as:

$$
AP = QR
$$

where:

- $Q$ is an orthogonal matrix.
- $R$ is an upper triangular or trapezoidal matrix.
- $P$ is a column permutation matrix.

QR solves the least-squares problem without explicitly forming
the normal equations, making it more resistant to numerical
errors associated with ill-conditioned matrices.

### 2.2 Normal Equations LLT

The normal equations are formed as:

$$
A^TAx = A^Tb
$$

Cholesky decomposition is then applied:

$$
A^TA = LL^T
$$

where $L$ is a lower triangular matrix.

Although this approach can be computationally efficient,
forming the normal equations squares the 2-norm condition
number of a full-column-rank matrix:

$$
\kappa_2(A^TA) = \kappa_2(A)^2
$$

Consequently, numerical errors can become significantly
amplified as the condition number of the original matrix
increases.

---

## 3. Experimental Methodology

### 3.1 Experimental Parameters

| Parameter | Value |
|---|---|
| Matrix dimensions | 512 × 64 and 4096 × 64 |
| Number of columns | 64 |
| Rows-to-columns ratios | 8:1 and 64:1 |
| Random seed | 3656 |
| Target condition numbers | 1, 10², 10⁴, 10⁶, 10⁸, 10¹⁰ |
| Timed trials per configuration | 31 |
| Numerical precision | Double precision |
| Total test matrices | 12 |
| Total solver configurations | 24 |
| Total timed solves | 744 |

The number of columns was kept constant at 64 while the number
of rows was increased from 512 to 4096. This isolates the effect
of increasing the number of equations while maintaining the
same number of unknowns.

### 3.2 Matrix Generation and Conditioning

Random matrices were generated using Eigen's
`MatrixXd::Random()` function. A fixed random seed of 3656
was used to ensure reproducibility within the same
computational environment.

Householder QR decomposition was used to construct matrices
$U$ and $V$ with orthonormal columns.

The test matrices were constructed using:

$$
A = U\Sigma V^T
$$

where $\Sigma$ is a diagonal matrix containing prescribed
singular values.

The 2-norm condition number is defined as:

$$
\kappa_2(A) =
\frac{\sigma_{\max}(A)}{\sigma_{\min}(A)}
$$

To generate matrices with controlled conditioning, the singular
values were logarithmically distributed according to:

$$
\sigma_i = \kappa^{-\frac{i}{n-1}},
\qquad i=0,1,\ldots,n-1
$$

This sets the largest singular value to 1 and the smallest
singular value to $1/\kappa$.

| Target condition number | Largest singular value | Smallest singular value |
|---:|---:|---:|
| 1 | 1 | 1 |
| 10² | 1 | 10⁻² |
| 10⁴ | 1 | 10⁻⁴ |
| 10⁶ | 1 | 10⁻⁶ |
| 10⁸ | 1 | 10⁻⁸ |
| 10¹⁰ | 1 | 10⁻¹⁰ |

Since multiplication by orthonormal matrices preserves
singular values, the resulting matrix inherits the prescribed
condition number up to floating-point rounding errors.

For each matrix dimension, six matrices with different target
condition numbers were constructed. The same orthonormal
matrices were reused across the six condition numbers within
each matrix size, while the singular values were varied.

Both solvers received the same input matrix for each
configuration to ensure a fair comparison.

### 3.3 Reference Solution

The expected solution was defined as a vector of ones:

$$
x_{\text{true}} = \mathbf{1}
$$

The right-hand-side vector was calculated using:

$$
b = Ax_{\text{true}}
$$

Both solvers were then used to recover the known solution.
This allowed the numerical accuracy of each method to be
directly evaluated.

### 3.4 Benchmarking Procedure

For each matrix dimension and target condition number:

1. Construct the test matrix with the prescribed condition number.
2. Calculate the right-hand-side vector using the known solution.
3. Perform an initial warm-up solve.
4. Execute each solver 31 times.
5. Record execution time, relative solution error, relative
   residual, and failed trials.
6. Calculate the median execution time.

The experiment consisted of 744 timed solves, excluding
the initial warm-up solves.

### 3.5 Benchmark Environment

| Parameter | Specification |
|---|---|
| CPU | Intel Xeon Gold 6226R @ 2.90 GHz |
| Available logical CPUs | 32 |
| Architecture | x86_64 |
| Operating system | Ubuntu 22.04 |
| Compiler | GCC (g++ 11.4.0) |
| Build system | CMake |
| Build configuration | Release |
| Compiler flags | `-O3 -DNDEBUG` |
| Execution environment | Course JupyterHub server |
| Eigen version | Development snapshot (`nightly-1476-ge4c4f9d91`) |
| C++ standard | C++23 |
| CMake requirement | 3.20 or later |

### 3.6 Reproducing the Experiment

To reproduce the benchmark, navigate to the comparison
directory and compile the program using CMake in Release mode:

```bash
cd EigenMetrics/implementations/colpivhouseholderqr_vs_llt

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/colpivhouseholderqr_vs_llt > results.csv
```

The implementation uses C++23 and the repository-provided
Eigen library located in `third_party/eigen`.

The generated `results.csv` contains median execution times,
relative solution errors, relative residuals, and solver
failures for each experimental configuration.

---

## 4. Performance Metrics

### 4.1 Median Execution Time

Execution time was measured using C++'s
`std::chrono::steady_clock`.

The median of 31 timed trials was recorded in microseconds
and converted to milliseconds for visualization.

The recorded LLT runtime includes the formation of the normal
equations, Cholesky factorization, and solution.

Lower execution time indicates greater computational efficiency.

### 4.2 Relative Solution Error

Relative solution error measures the difference between the
computed solution and the known correct solution:

$$
E_{\text{rel}} =
\frac{\|\hat{x}-x_{\text{true}}\|_2}
{\|x_{\text{true}}\|_2}
$$

A smaller relative solution error indicates a more accurate
computed solution.

### 4.3 Relative Residual

The relative residual measures how closely the computed
solution satisfies the original system:

$$
R_{\text{rel}} =
\frac{\|A\hat{x}-b\|_2}
{\|b\|_2}
$$

A small residual indicates that the computed solution closely
satisfies the original equations. However, it does not
necessarily guarantee an accurate solution when the matrix
is ill-conditioned.

### 4.4 Computational Speedup

The computational speedup of LLT relative to QR is defined as:

$$
S = \frac{t_{\text{QR}}}{t_{\text{LLT}}}
$$

- $S > 1$: LLT is faster than QR.
- $S = 1$: Both methods have equal execution times.
- $S < 1$: QR is faster than LLT.

### 4.5 Solver Failures

A trial was classified as unsuccessful if the solver reported
a failure or returned a non-finite solution.

Configurations in which all trials failed were recorded as
`NaN` rather than assigning misleading execution times,
solution errors, or residuals.

---

## 5. Results and Discussion

The recorded results are available in [results.csv](../implementations/colpivhouseholderqr_vs_llt/results/results.csv).

### 5.1 Median Execution Time

![Median Execution Time](Figures/1_time_vs_condition.png)

*Figure 1. Median execution time as a function of target
condition number for both matrix dimensions.*

LLT consistently achieved lower execution times than QR for
all configurations in which both methods successfully
computed a solution.

| Matrix dimensions | QR runtime (ms) | LLT runtime (ms) |
|---|---:|---:|
| 512 × 64 | 0.66–0.69 | 0.39–0.42 |
| 4096 × 64 | 6.70–6.82 | 2.94–2.97 |

Execution time remained relatively constant as the condition
number increased. Matrix dimensions and solver selection had
a much greater observed influence on execution time than
matrix conditioning.

Increasing the number of rows increased the computational
cost of both methods. However, LLT maintained a greater
computational advantage for the taller matrix.

LLT failed at a target condition number of 10¹⁰ for both
matrix dimensions.

### 5.2 Relative Solution Error

![Relative Solution Error](Figures/2_error_vs_condition.png)

*Figure 2. Relative solution error as a function of target
condition number on logarithmic axes.*

Both methods produced highly accurate solutions for
well-conditioned matrices. However, their numerical accuracy
diverged significantly as the condition number increased.

QR exhibited substantially slower error growth than LLT.
The observed behavior is consistent with the approximate
theoretical reference trends:

$$
E_{\text{QR}} \sim O(\kappa\epsilon)
$$

$$
E_{\text{LLT}} \sim O(\kappa^2\epsilon)
$$

where $\epsilon$ represents machine epsilon.

For double-precision floating-point arithmetic:

$$
\epsilon \approx 2.22 \times 10^{-16}
$$

These reference trends are not strict error bounds for
every test matrix.

At a target condition number of 10⁸, the following relative
solution errors were observed:

| Matrix dimensions | QR solution error | LLT solution error |
|---|---:|---:|
| 512 × 64 | 3.01 × 10⁻¹⁰ | 9.02% |
| 4096 × 64 | 3.14 × 10⁻¹⁰ | 29.04% |

Despite successfully completing the factorization at this
condition number, LLT produced significantly less accurate
solutions.

This demonstrates that successful execution alone does not
guarantee numerical accuracy.

QR maintained substantially higher accuracy throughout
the tested condition number range.

### 5.3 Relative Residual

![Relative Residual](Figures/3_residual_vs_condition.png)

*Figure 3. Relative residual as a function of target condition
number on logarithmic axes.*

QR maintained relative residuals close to machine precision
throughout the tested condition number range.

In contrast, the relative residual associated with LLT
increased substantially as the condition number increased.

An important observation is that LLT maintained relatively
small residuals even when its solution errors became large.

For example, at a target condition number of 10⁸, LLT produced
the following results for the 4096 × 64 matrix:

| Metric | Value |
|---|---:|
| Relative solution error | 29.04% |
| Relative residual | 1.81 × 10⁻⁸ |

Although the relative residual remained small, the computed
solution differed significantly from the known correct solution.

This demonstrates why the residual alone should not be used
to evaluate solution accuracy in ill-conditioned systems.

### 5.4 Computational Speedup

![Computational Speedup](Figures/4_speedup_vs_condition.png)

*Figure 4. Computational speedup of LLT relative to QR for
both matrix dimensions.*

| Matrix dimensions | Mean LLT speedup |
|---|---:|
| 512 × 64 | 1.66× |
| 4096 × 64 | 2.28× |

LLT provided a greater computational advantage for the taller
matrix. This suggests that the normal equations approach may
be particularly attractive for highly overdetermined systems
when matrix conditioning is sufficiently favorable.

The computational speedup remained relatively consistent
across the successful condition number configurations.

However, this computational advantage must be evaluated
against the loss of numerical accuracy and stability.

Speedup was not calculated at a condition number of 10¹⁰
because all LLT trials failed.

### 5.5 Numerical Stability and Solver Failures

The following table summarizes solver failures across both
matrix dimensions.

| Target condition number | QR failures | LLT failures |
|---:|---:|---:|
| 1 | 0/62 | 0/62 |
| 10² | 0/62 | 0/62 |
| 10⁴ | 0/62 | 0/62 |
| 10⁶ | 0/62 | 0/62 |
| 10⁸ | 0/62 | 0/62 |
| 10¹⁰ | 0/62 | 62/62 |
| **Total** | **0/372** | **62/372** |

QR successfully completed all 372 timed trials according
to the implemented failure criterion.

LLT failed all 31 trials for each matrix dimension at a
target condition number of 10¹⁰.

This behavior can be explained by the relationship between
the condition number of the original matrix and the condition
number of the normal equations:

| Condition number of A | Condition number of AᵀA |
|---:|---:|
| 1 | 1 |
| 10² | 10⁴ |
| 10⁴ | 10⁸ |
| 10⁶ | 10¹² |
| 10⁸ | 10¹⁶ |
| 10¹⁰ | 10²⁰ |

At sufficiently high condition numbers, floating-point
rounding errors can cause the computed normal equations
matrix to lose positive definiteness, resulting in
Cholesky factorization failure.

---

## 6. Solver Recommendations

| Application priority | Recommended method |
|---|---|
| Computational speed with favorable conditioning | Normal Equations LLT |
| Well-conditioned systems | Normal Equations LLT |
| Highly overdetermined, well-conditioned systems | Normal Equations LLT |
| Numerical accuracy | ColPivHouseholderQR |
| Ill-conditioned systems | ColPivHouseholderQR |
| Unknown matrix conditioning | ColPivHouseholderQR |
| Numerical reliability | ColPivHouseholderQR |

### When to Use Normal Equations LLT

LLT is a suitable option when computational efficiency is
the primary objective and the matrix is sufficiently
well-conditioned for the required solution accuracy.

It may be particularly beneficial for tall, overdetermined
systems when computational cost is a major consideration.

### When to Use ColPivHouseholderQR

QR is preferable when numerical accuracy and stability are
more important than execution time.

It is also the safer choice between the two tested methods
when the condition number of the matrix is unknown or when
the system is expected to be ill-conditioned.

These recommendations are based on the tested configurations
and are not intended as universal performance guarantees.

---

## 7. Limitations

- Only two matrix dimensions were evaluated.
- The number of columns was fixed at 64.
- Only one random seed was used.
- Only one matrix per size and condition number was evaluated.
- The same input matrix was reused across all 31 trials.
- Only dense, consistent overdetermined systems were tested.
- No noisy or inconsistent systems were evaluated.
- Memory consumption was not measured.
- Actual condition numbers were not independently verified.
- Relative solution errors and residuals represent the last
  successful trial rather than an average across all trials.
- Solver success does not necessarily indicate that a
  solution meets a particular accuracy requirement.
- Execution times depend on hardware, compiler optimization,
  Eigen configuration, and the computational environment.
- Benchmarks were conducted on a shared JupyterHub server.
  Concurrent workloads may introduce variability in execution times.

Future investigations could include varying the number of
columns, testing additional random seeds, evaluating noisy
or inconsistent systems, and comparing memory requirements.

---

## 8. Conclusion

The experimental results demonstrate a clear trade-off between
computational efficiency and numerical stability.

Normal Equations LLT achieved average computational speedups
of approximately 1.66× and 2.28× for the two tested matrix
dimensions.

However, its numerical accuracy deteriorated significantly
as the condition number increased, eventually resulting
in complete solver failure at a target condition number
of 10¹⁰.

ColPivHouseholderQR required greater computational time but
maintained substantially higher solution accuracy, smaller
residuals, and greater numerical reliability throughout
the tested condition number range.

Therefore, Normal Equations LLT is an attractive option
for well-conditioned systems where computational speed is
prioritized, whereas ColPivHouseholderQR is the more reliable
option for systems with poor or unknown conditioning.

---

## References

- [Eigen C++ Linear Algebra Library](https://libeigen.gitlab.io/)
- [Eigen Matrix Decompositions](https://libeigen.gitlab.io/eigen/docs-master/group__TopicLinearAlgebraDecompositions.html)
- [Eigen Least Squares Solving](https://libeigen.gitlab.io/eigen/docs-master/group__LeastSquares.html)
