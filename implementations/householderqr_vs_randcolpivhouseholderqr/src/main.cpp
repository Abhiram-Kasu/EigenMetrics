#include <Eigen/Dense>
#include <Eigen/QR>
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

    // Initialize
    Eigen::HouseholderQR<MatrixXd> qr(A);

    Eigen::RandColPivHouseholderQR<MatrixXd> randQR;
    randQR.setSeed(42);
    randQR.setThreshold(1e-12);
    randQR.compute(A);


    VectorXd qrX = qr.solve(b);
    VectorXd randX = randQR.solve(b);

    // Time HouseholderQR
    auto start = Clock::now();

    for (int i = 0; i < repeats; ++i) {
        qr.compute(A);
        qrX = qr.solve(b);
    }

    double qrTime =
        std::chrono::duration<double, std::milli>(
            Clock::now() - start).count() / repeats;

    // Time randomized QR
    start = Clock::now();

    for (int i = 0; i < repeats; ++i) {
        randQR.compute(A);
        randX = randQR.solve(b);
    }

    double randTime =
        std::chrono::duration<double, std::milli>(
            Clock::now() - start).count() / repeats;

    // Calculate relative residuals
    double qrResidual =
        (A * qrX - b).norm() / b.norm();

    double randResidual =
        (A * randX - b).norm() / b.norm();

    std::string qrError = "NA";
    std::string randError = "NA";

    // Only compare solution vectors for tall systems
    if (A.rows() >= A.cols()) {
        double error1 =
            (qrX - originalX).norm() / originalX.norm();

        double error2 =
            (randX - originalX).norm() / originalX.norm();

        std::cout << name << ',' << A.rows() << ','
                  << A.cols() << ",HouseholderQR,"
                  << qrTime << ',' << qrResidual << ','
                  << error1 << ",NA\n";

        std::cout << name << ',' << A.rows() << ','
                  << A.cols() << ",RandColPivHouseholderQR,"
                  << randTime << ',' << randResidual << ','
                  << error2 << ',' << randQR.rank() << '\n';
    } else {
        std::cout << name << ',' << A.rows() << ','
                  << A.cols() << ",HouseholderQR,"
                  << qrTime << ',' << qrResidual
                  << ",NA,NA\n";

        std::cout << name << ',' << A.rows() << ','
                  << A.cols() << ",RandColPivHouseholderQR,"
                  << randTime << ',' << randResidual
                  << ",NA," << randQR.rank() << '\n';
    }
}

int main() {
    std::srand(42);
    Eigen::setNbThreads(1);

    std::cout << std::scientific << std::setprecision(6);

    std::cout << "case,rows,cols,method,average_ms,"
                 "relative_residual,relative_solution_error,"
                 "estimated_rank\n";

    compare("tall", MatrixXd::Random(300, 30));

    compare("wide", MatrixXd::Random(30, 300));

    compare("very_tall", MatrixXd::Random(1500, 30));

    compare("very_wide", MatrixXd::Random(30, 1500));

    MatrixXd difficult = MatrixXd::Random(300, 30);

    difficult.col(29) =
        difficult.col(0) + 1e-8 * difficult.col(29).eval();

    compare("nearly_dependent_columns", difficult);

    compare("large_tall", MatrixXd::Random(5000, 300));

    compare("large_wide", MatrixXd::Random(300, 5000));

    MatrixXd largeDifficult = MatrixXd::Random(5000, 300);

    largeDifficult.col(299) =
        largeDifficult.col(0)
        + 1e-8 * largeDifficult.col(299).eval();

    compare("large_nearly_dependent", largeDifficult);

    compare("extremely_tall", MatrixXd::Random(30000, 30));

    compare("extremely_wide", MatrixXd::Random(30, 30000));

    compare("large_dense_tall", MatrixXd::Random(10000, 500));

    compare("large_dense_wide", MatrixXd::Random(500, 10000));

    return 0;
}





