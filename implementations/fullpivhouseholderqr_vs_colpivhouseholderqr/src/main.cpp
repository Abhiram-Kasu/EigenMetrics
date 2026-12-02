#include <Eigen/Dense>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

using Eigen::MatrixXd;
using Eigen::VectorXd;
using Clock = std::chrono::steady_clock;

void compare(const std::string& name, const MatrixXd& A) {
    VectorXd originalX = VectorXd::Random(A.cols());
    VectorXd b = A * originalX;
    const int repeats = 5;

    // Start with one untimed run of each method.
    Eigen::ColPivHouseholderQR<MatrixXd> columnQR(A);
    Eigen::FullPivHouseholderQR<MatrixXd> fullQR(A);
    columnQR.setThreshold(1e-12);
    fullQR.setThreshold(1e-12);
    VectorXd columnX = columnQR.solve(b);
    VectorXd fullX = fullQR.solve(b);

    // Time factorization and solving together, then average five runs.
    auto start = Clock::now();
    for (int i = 0; i < repeats; ++i) {
        columnQR.compute(A);
        columnX = columnQR.solve(b);
    }
    double columnTime = std::chrono::duration<double, std::milli>(
        Clock::now() - start).count() / repeats;

    start = Clock::now();
    for (int i = 0; i < repeats; ++i) {
        fullQR.compute(A);
        fullX = fullQR.solve(b);
    }
    double fullTime = std::chrono::duration<double, std::milli>(
        Clock::now() - start).count() / repeats;

    // Check how closely each answer satisfies Ax = b.
    // For wide systems, several different x vectors can be correct.
    double columnResidual = (A * columnX - b).norm() / b.norm();
    double fullResidual = (A * fullX - b).norm() / b.norm();

    std::cout << name << ',' << A.rows() << ',' << A.cols()
              << ",ColPivHouseholderQR," << columnTime << ','
              << columnResidual << ',' << columnQR.rank() << '\n';
    std::cout << name << ',' << A.rows() << ',' << A.cols()
              << ",FullPivHouseholderQR," << fullTime << ','
              << fullResidual << ',' << fullQR.rank() << '\n';
}

int main() {
    std::srand(42);
    Eigen::setNbThreads(1);
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "case,rows,cols,method,average_ms,relative_residual,estimated_rank\n";

    compare("tall", MatrixXd::Random(300, 30));
    compare("wide", MatrixXd::Random(30, 300));
    compare("very_tall", MatrixXd::Random(1500, 30));
    compare("very_wide", MatrixXd::Random(30, 1500));

    // Make two columns almost identical to create a harder tall system.
    MatrixXd difficult = MatrixXd::Random(300, 30);
    difficult.col(29) = difficult.col(0) + 1e-8 * difficult.col(29).eval();
    compare("nearly_dependent_columns", difficult);
    return 0;
}
