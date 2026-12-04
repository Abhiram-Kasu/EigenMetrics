# HouseholderQR vs. RandColPivHouseholderQR

Soumya

## Findings and Recommendation

**HouseholderQR was faster for all 12 matrices tested.** However RandColPivHouseholderQR produced smaller relative residuals for all five wide matrices.

For tall matrices both methods produced relatively similar results in terms of accuracy. When working with matrices that had nearly dependent columns both methods had larger solution errors even though their relative residuals remained small.

Based on my results I would recommend starting with HouseholderQR when runtime is the main priority and the matrix has full column rank. RandColPivHouseholderQR may be a better option when working with wide matrices where residual accuracy or rank detection is more important.

## Setup

For my portion of this project I wanted to compare HouseholderQR and RandColPivHouseholderQR to see how adding randomized column pivoting affects runtime and accuracy when solving extremely non square matrices.

HouseholderQR performs QR decomposition without rearranging the columns of the matrix. RandColPivHouseholderQR uses randomized techniques to help determine which columns to pivot. This can be useful when working with matrices that have nearly dependent columns.

I tested both methods using 12 different matrices with random entries. I wanted to include a variety of matrix sizes and shapes to see if either method performed better as the matrices became larger or more rectangular.

For two of the test cases, I made the last column almost identical to the first column by adding a random perturbation scaled by `1e-8`. I wanted to see how both methods would perform when the system became more difficult to solve.

For each matrix A I generated a random vector x and calculated b = Ax. Both methods received the same A and b to make sure the comparison was consistent.

I used double precision a random seed of 42 and one Eigen thread. Each method was run once before timing and the runtime was averaged over five runs. Runtime includes both factorization and solving the system.

One important thing to note is that RandColPivHouseholderQR does not always use randomized column pivoting. Eigen uses classical column pivoting for smaller matrices as an optimization because the additional work of creating randomized sketches may not be worth it.

With the default block size settings, Eigen requires the smaller dimension of the matrix to be at least 192 to enter the randomized blocked algorithm.

Based on Eigen's implementation, 7 of my 12 test cases use classical column pivoting while the remaining 5 enter the randomized blocked algorithm. The matrices with a smaller dimension of 30 use classical column pivoting while those with a smaller dimension of 300 or 500 enter the randomized algorithm.

This is important when interpreting the results because not every test case directly compares HouseholderQR to actual randomized column pivoting. However the results still show how both Eigen solvers perform when using their default settings.

## Results

I compared both methods using average runtime relative residual and relative solution error.

Relative residual was calculated using:

`relative residual = norm(Ax - b) / norm(b)`

This measures how closely the computed solution satisfies the original equation Ax = b.

Speedup was calculated by dividing the HouseholderQR runtime by the RandColPivHouseholderQR runtime. A value greater than 1 means that RandColPivHouseholderQR was faster.

All runtimes are measured in milliseconds. HHQR refers to HouseholderQR and RCPQR refers to RandColPivHouseholderQR.

| Test Case | Matrix Dimensions | HHQR Time (ms) | RCPQR Time (ms) | Speedup | HHQR Residual | RCPQR Residual |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Tall | 300 × 30 | 0.1166 | 0.1323 | 0.88× | 3.69e-16 | 3.74e-16 |
| Wide | 30 × 300 | 0.1413 | 0.2319 | 0.61× | 2.92e-15 | 4.31e-16 |
| Very tall | 1500 × 30 | 0.4439 | 0.5907 | 0.75× | 3.17e-16 | 3.86e-16 |
| Very wide | 30 × 1500 | 0.1579 | 0.3778 | 0.42× | 1.58e-14 | 5.07e-16 |
| Nearly dependent | 300 × 30 | 0.0386 | 0.0410 | 0.94× | 4.05e-16 | 3.43e-16 |
| Large tall | 5000 × 300 | 26.6919 | 31.5072 | 0.85× | 5.87e-16 | 6.19e-16 |
| Large wide | 300 × 5000 | 20.7487 | 36.9645 | 0.56× | 2.72e-14 | 2.79e-15 |
| Large nearly dependent | 5000 × 300 | 23.2082 | 31.4653 | 0.74× | 6.05e-16 | 6.12e-16 |
| Extremely tall | 30000 × 30 | 3.5566 | 4.9012 | 0.73× | 7.81e-16 | 8.59e-16 |
| Extremely wide | 30 × 30000 | 3.5423 | 8.2117 | 0.43× | 1.19e-15 | 6.06e-16 |
| Large dense tall | 10000 × 500 | 120.4259 | 141.9960 | 0.85× | 7.33e-16 | 7.19e-16 |
| Large dense wide | 500 × 10000 | 112.3717 | 171.1667 | 0.66× | 1.04e-13 | 6.36e-15 |

### Runtime

From these results, we can see that HouseholderQR was faster for every matrix tested. The largest difference was for the 30 × 1500 matrix where HouseholderQR was approximately 2.39 times faster.

I originally wanted to see if RandColPivHouseholderQR would become faster as the matrices became larger. However, even for the largest matrices tested, HouseholderQR still had a smaller runtime. One possible reason for this is the additional work that comes with column pivoting.

### Relative Residual

One thing I noticed was that although HouseholderQR was faster, RandColPivHouseholderQR consistently produced smaller residuals for wide matrices.

For example for the 30 × 1500 matrix the relative residual decreased from `1.58e-14` to `5.07e-16`. This is approximately a 31 times reduction in the residual.

For tall matrices, both methods produced relatively similar residuals. Overall, both methods were able to satisfy the original equations with very small residuals.

### Relative Solution Error

I also calculated the relative solution error because I wanted to see how close the computed solution was to the original vector x.

`relative solution error = norm(x_computed - x_original) / norm(x_original)`

I only calculated this for tall matrices because wide matrices can have multiple valid solutions. Comparing the computed solution to one original solution would not necessarily be a fair way of measuring accuracy for wide matrices.

| Test Case | Matrix Dimensions | HouseholderQR | RandColPivHouseholderQR |
| --- | --- | ---: | ---: |
| Tall | 300 × 30 | 2.73e-16 | 3.49e-16 |
| Very tall | 1500 × 30 | 2.32e-16 | 3.10e-16 |
| Nearly dependent | 300 × 30 | 9.54e-10 | 2.83e-09 |
| Large tall | 5000 × 300 | 5.30e-16 | 5.76e-16 |
| Large nearly dependent | 5000 × 300 | 9.37e-10 | 4.22e-09 |
| Extremely tall | 30000 × 30 | 7.45e-16 | 8.29e-16 |
| Large dense tall | 10000 × 500 | 6.75e-16 | 6.55e-16 |

For the regular tall matrices both methods produced relatively similar solution errors around `1e-16`. However when I introduced nearly dependent columns the solution errors increased to around `1e-9` for both methods.

Something I found interesting was that HouseholderQR produced smaller solution errors for both of the nearly dependent matrices. For the larger nearly dependent matrix the solution error for HouseholderQR was approximately 4.5 times smaller.

Even though the solution errors increased, the relative residuals remained around `1e-16`. This shows that having a small residual does not always mean that the computed solution is close to the original solution.

### Estimated Rank

Another difference between the two methods is that RandColPivHouseholderQR provides an estimate of the numerical rank of the matrix.

I used a rank threshold of `1e-12` and the estimated rank matched the expected rank for all 12 matrices.

Since HouseholderQR does not provide a numerical rank estimate, I reported its estimated rank as `NA` in the results.

## Limitations

Although these results give us an idea of when each method might be useful all experiments were conducted on one computer using one randomly generated matrix per test case. Runtime may vary depending on the computer being used. I used a MacBook Air with an M4 chip and memory 16GB. Apple clang version 17.0.0. 

Another limitation is that RandColPivHouseholderQR may use regular column pivoting instead of randomized pivoting for smaller matrices. I did not record which implementation was used for each test case.

I also did not test matrices that were exactly rank deficient. I think it would be interesting to test more random seeds and different levels of conditioning in the future to see if the same patterns continue.

These results provide information about runtime and accuracy but do not necessarily prove that one method is more numerically stable than the other.

## Reproduce

The raw results can be found in [results.csv](../implementations/householderqr_vs_randcolpivhouseholderqr/results/results.csv).

The code used for the comparison can be found in [main.cpp](../implementations/householderqr_vs_randcolpivhouseholderqr/src/main.cpp).

From the root of the repository:

```sh
git submodule update --init --recursive

cd implementations/householderqr_vs_randcolpivhouseholderqr

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

cmake --build build

mkdir -p results

./build/householderqr_vs_randcolpivhouseholderqr > results/results.csv
```

## References

- [Eigen Linear Algebra Decompositions](https://libeigen.gitlab.io/eigen/docs-master/group__TopicLinearAlgebraDecompositions.html)
- [HouseholderQR](https://libeigen.gitlab.io/eigen/docs-master/classEigen_1_1HouseholderQR.html)
- [RandColPivHouseholderQR](https://libeigen.gitlab.io/eigen/docs-master/classEigen_1_1RandColPivHouseholderQR.html)