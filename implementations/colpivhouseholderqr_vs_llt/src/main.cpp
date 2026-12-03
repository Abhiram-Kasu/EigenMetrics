#ifndef NDEBUG
#define NDEBUG
#endif
#include <Eigen/Cholesky>
#include <Eigen/QR>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>

using namespace std;
using Eigen::MatrixXd;
using Eigen::VectorXd;
using Clock = chrono::steady_clock;

constexpr int trials = 31;

struct Result {
    VectorXd solution;
    bool success;
};

struct Measurement {
    double median_us;
    double relative_error;
    double relative_residual;
    int failures;
};

Result solve_qr(const MatrixXd& a, const VectorXd& b) {
    return {a.colPivHouseholderQr().solve(b), true};
}

Result solve_cholesky(const MatrixXd& a, const VectorXd& b) {
    const MatrixXd gram = a.transpose() * a;
    const VectorXd rhs = a.transpose() * b;

    const Eigen::LLT<MatrixXd> llt(gram);

    if (llt.info() != Eigen::Success) {
        return {VectorXd{}, false};
    }

    return {llt.solve(rhs), true};
}

template <typename Solver>
Measurement measure(Solver solve, const MatrixXd& a,
                    const VectorXd& b, const VectorXd& expected) {

    const double missing = numeric_limits<double>::quiet_NaN();

    // Warm up before timing
    (void)solve(a, b);

    array<double, trials> times{};
    Measurement measurement{0.0, missing, missing, 0};

    for (double& time : times) {
        const auto start = Clock::now();
        const Result result = solve(a, b);
        const auto end = Clock::now();

        time = chrono::duration<double, micro>(end - start).count();

        if (!result.success || !result.solution.allFinite()) {
            ++measurement.failures;
            continue;
        }

        measurement.relative_error =
            (result.solution - expected).norm() / expected.norm();

        measurement.relative_residual =
            (a * result.solution - b).norm() / b.norm();
    }

    sort(times.begin(), times.end());
    // If every trial failed, the time only measures how long it took to fail,
    // so report NaN instead of a misleading number.
    measurement.median_us = (measurement.failures == trials)
                                ? missing
                                : times[trials / 2];

    return measurement;
}

void print_row(Eigen::Index rows, Eigen::Index cols,
               double condition, const char* method,
               const Measurement& m) {

    cout << rows << ','
         << cols << ','
         << condition << ','
         << method << ','
         << m.median_us << ','
         << m.relative_error << ','
         << m.relative_residual << ','
         << m.failures << '\n';
}

int main() {

    constexpr Eigen::Index cols = 64;

    // Fixed seed for repeatable inputs
    srand(3656);

    const MatrixXd right_seed = MatrixXd::Random(cols, cols);

    const MatrixXd v =
        right_seed.householderQr().householderQ() *
        MatrixXd::Identity(cols, cols);

    const VectorXd expected = VectorXd::Ones(cols);

    // CSV column headers
    cout << setprecision(9)
         << "rows,cols,target_condition,method,median_us,"
         << "relative_solution_error,relative_residual,"
         << "failed_trials\n";

    // Test different matrix dimensions
    for (const Eigen::Index rows : {512, 4096}) {

        const MatrixXd left_seed = MatrixXd::Random(rows, cols);

        const MatrixXd u =
            left_seed.householderQr().householderQ() *
            MatrixXd::Identity(rows, cols);

        // Test different condition numbers
        for (const double condition :
             {1.0, 1e2, 1e4, 1e6, 1e8, 1e10}) {

            VectorXd spectrum(cols);

            // Generate logarithmically spaced singular values
            for (Eigen::Index i = 0; i < cols; ++i) {
                spectrum(i) =
                    pow(condition, -double(i) / (cols - 1));
            }

            const MatrixXd a =
                u * spectrum.asDiagonal() * v.transpose();

            const VectorXd b = a * expected;

            // QR decomposition
            print_row(rows, cols, condition,
                      "ColPivHouseholderQR",
                      measure(solve_qr, a, b, expected));

            // Cholesky decomposition using normal equations
            print_row(rows, cols, condition,
                      "NormalEquationsLLT",
                      measure(solve_cholesky, a, b, expected));
        }
    }

    return 0;
}