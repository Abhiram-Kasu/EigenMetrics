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
    Eigen::FullPivLU<MatrixXd> lu;
    Eigen::CompleteOrthogonalDecomposition<MatrixXd> cod;

    lu.setThreshold(1e-12);
    cod.setThreshold(1e-12);

    lu.compute(A);
    cod.compute(A);

    VectorXd luX = lu.solve(b);
    VectorXd codX = cod.solve(b);

    // Time factorization and solving together.
    auto start = Clock::now();
    for (int i = 0; i < repeats; ++i) {
        lu.compute(A);
        luX = lu.solve(b);
    }
    double luTime = std::chrono::duration<double, std::milli>(
        Clock::now() - start).count() / repeats;

    start = Clock::now();
    for (int i = 0; i < repeats; ++i) {
        cod.compute(A);
        codX = cod.solve(b);
    }
    double codTime = std::chrono::duration<double, std::milli>(
        Clock::now() - start).count() / repeats;

    // Calculate relative residuals.
    double luResidual = (A * luX - b).norm() / b.norm();
    double codResidual = (A * codX - b).norm() / b.norm();

    // Calculate solution norms.
    double luNorm = luX.norm();
    double codNorm = codX.norm();

    std::cout << name << ',' << A.rows() << ',' << A.cols()
              << ",FullPivLU," << luTime << ','
              << luResidual << ',' << lu.rank() << ','
              << luNorm << '\n';

    std::cout << name << ',' << A.rows() << ',' << A.cols()
              << ",CompleteOrthogonalDecomposition," << codTime << ','
              << codResidual << ',' << cod.rank() << ','
              << codNorm << '\n';
}

int main() {
    std::srand(42);
    Eigen::setNbThreads(1);
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "case,rows,cols,method,average_ms,"
                 "relative_residual,estimated_rank,solution_norm\n";

    compare("tall", MatrixXd::Random(300, 30));
    compare("wide", MatrixXd::Random(30, 300));
    compare("very_tall", MatrixXd::Random(1500, 30));
    compare("very_wide", MatrixXd::Random(30, 1500));

    // Make two columns almost identical.
    MatrixXd difficult = MatrixXd::Random(300, 30);
    difficult.col(29) = difficult.col(0) 
                     + 1e-8 * difficult.col(29).eval();

    compare("nearly_dependent_columns", difficult);

    return 0;
}
