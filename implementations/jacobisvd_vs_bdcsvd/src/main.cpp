#include <Eigen/SVD>

#include <charconv>
#include <chrono>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <format>
#include <print>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace {
using Matrix = Eigen::MatrixXd;
using Clock = std::chrono::steady_clock;

struct Shape {
    Eigen::Index rows;
    Eigen::Index cols;
};

struct Options {
    int repetitions = 9;
    int warmups = 2;
    std::uint64_t seed = 20261202;
    bool sweep = false;
};

template <std::integral Integer>
    requires(!std::same_as<Integer, bool>)
auto parse_integer(std::string_view text) -> Integer {
    auto value = Integer{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) {
        throw std::invalid_argument("Expected an integer argument");
    }
    return value;
}

auto parse_options(int argc, char* argv[]) -> Options {
    auto options = Options{};
    for (auto i = 1; i < argc; ++i) {
        const auto argument = std::string_view{argv[i]};
        if (argument == "--sweep") {
            options.sweep = true;
            continue;
        }
        if (i + 1 == argc) {
            throw std::invalid_argument("Missing option value");
        }
        const auto value = std::string_view{argv[++i]};
        if (argument == "--repetitions") {
            options.repetitions = parse_integer<int>(value);
        } else if (argument == "--warmups") {
            options.warmups = parse_integer<int>(value);
        } else if (argument == "--seed") {
            options.seed = parse_integer<std::uint64_t>(value);
        } else {
            throw std::invalid_argument("Unknown option");
        }
    }
    if (options.repetitions < 3 || options.warmups < 1) {
        throw std::invalid_argument("Use at least 3 repetitions and 1 warmup");
    }
    return options;
}

auto make_matrix(Shape shape, std::uint64_t seed) -> Matrix {
    auto random = std::mt19937_64{seed};
    auto matrix = Matrix(shape.rows, shape.cols);
    for (auto i = Eigen::Index{0}; i < matrix.size(); ++i) {
        matrix.data()[i] = 2.0 * static_cast<double>(random() >> 11) * 0x1.0p-53 - 1.0;
    }
    return matrix;
}

template <typename Svd>
concept SvdDecomposition = requires(Svd& svd, const Matrix& matrix) {
    { svd.compute(matrix) } -> std::same_as<Svd&>;
    { svd.info() } -> std::same_as<Eigen::ComputationInfo>;
    { svd.singularValues().allFinite() } -> std::convertible_to<bool>;
};

template <SvdDecomposition Svd> auto measure(Svd& svd, const Matrix& matrix) -> double {
    const auto start = Clock::now();
    svd.compute(matrix);
    const auto stop = Clock::now();
    if (svd.info() != Eigen::Success || !svd.singularValues().allFinite()) {
        throw std::runtime_error("SVD failed to produce finite, converged results");
    }
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

struct Accuracy {
    double reconstruction = 0.0;
    double u_orthogonality = 0.0;
    double v_orthogonality = 0.0;
};

template <SvdDecomposition Svd>
    requires requires(const Svd& svd) {
        svd.matrixU();
        svd.matrixV();
    }
auto check_vectors(const Matrix& matrix, const Svd& svd) -> Accuracy {
    const auto identity = Matrix{Matrix::Identity(matrix.cols(), matrix.cols())};
    return {
        (matrix - svd.matrixU() * svd.singularValues().asDiagonal() * svd.matrixV().transpose())
                .norm() /
            matrix.norm(),
        (svd.matrixU().transpose() * svd.matrixU() - identity).norm(),
        (svd.matrixV().transpose() * svd.matrixV() - identity).norm(),
    };
}

auto require_accuracy(double error) -> void {
    if (!std::isfinite(error) || error > 1e-10) {
        throw std::runtime_error("Accuracy check exceeded 1e-10");
    }
}

template <int Flags>
auto benchmark(const Matrix& matrix, const Options& options, std::uint64_t matrix_seed,
               std::span<const int> switches) -> void {
    auto jacobi = Eigen::JacobiSVD<Matrix, Flags>(matrix.rows(), matrix.cols());
    auto decompositions = std::vector<Eigen::BDCSVD<Matrix, Flags>>(switches.size());
    auto names = std::vector<std::string>{"JacobiSVD"};
    for (auto i = std::size_t{0}; i < switches.size(); ++i) {
        decompositions[i].setSwitchSize(switches[i]);
        names.push_back(options.sweep ? std::format("BDCSVD_{}", switches[i]) : "BDCSVD");
    }
    for (auto i = 0; i < options.warmups; ++i) {
        measure(jacobi, matrix);
        for (auto& svd : decompositions) {
            measure(svd, matrix);
        }
    }

    auto timings = std::vector(static_cast<std::size_t>(options.repetitions),
                               std::vector<double>(names.size()));
    for (auto i = 0; i < options.repetitions; ++i) {
        const auto first = (static_cast<std::uint64_t>(i) + options.seed) % names.size();
        for (auto step = std::size_t{0}; step < names.size(); ++step) {
            const auto method = (first + step) % names.size();
            timings[i][method] =
                method == 0 ? measure(jacobi, matrix) : measure(decompositions[method - 1], matrix);
        }
    }

    auto disagreements = std::vector<double>(names.size());
    auto accuracy = std::vector<Accuracy>(names.size());
    if constexpr (Flags != 0) {
        accuracy[0] = check_vectors(matrix, jacobi);
    }
    for (auto i = std::size_t{0}; i < decompositions.size(); ++i) {
        const auto& svd = decompositions[i];
        disagreements[i + 1] = (jacobi.singularValues() - svd.singularValues()).norm() /
                               jacobi.singularValues().norm();
        require_accuracy(disagreements[i + 1]);
        if constexpr (Flags != 0) {
            accuracy[i + 1] = check_vectors(matrix, svd);
        }
    }
    if (!options.sweep) {
        disagreements[0] = disagreements[1];
    }
    for (const auto& result : accuracy) {
        require_accuracy(result.reconstruction);
        require_accuracy(result.u_orthogonality);
        require_accuracy(result.v_orthogonality);
    }

    constexpr auto mode = std::string_view{Flags == 0 ? "values" : "thin_uv"};
    for (auto trial = std::size_t{0}; trial < timings.size(); ++trial) {
        for (auto method = std::size_t{0}; method < names.size(); ++method) {
            const auto& result = accuracy[method];
            std::print("{},{},{},{},{},{},{:.9f},{:.6e},", matrix_seed, matrix.rows(),
                       matrix.cols(), mode, names[method], trial + 1, timings[trial][method],
                       disagreements[method]);
            if constexpr (Flags == 0) {
                std::println("NA,NA,NA");
            } else {
                std::println("{:.6e},{:.6e},{:.6e}", result.reconstruction, result.u_orthogonality,
                             result.v_orthogonality);
            }
        }
    }
}
}

auto main(int argc, char* argv[]) -> int {
    try {
        const auto options = parse_options(argc, argv);
        auto shapes = std::vector{
            Shape{80, 8},     Shape{800, 8},     Shape{8000, 8},   Shape{320, 32},
            Shape{3200, 32},  Shape{32000, 32},  Shape{1280, 128}, Shape{12800, 128},
            Shape{2560, 256}, Shape{25600, 256},
        };
        const auto switches = options.sweep ? std::vector{3, 8, 16, 32} : std::vector{16};
        if (options.sweep) {
            shapes.clear();
            for (auto cols = 3; cols <= 64; ++cols) {
                if (cols > 32 && cols != 40 && cols != 48 && cols != 64) {
                    continue;
                }
                for (const auto ratio : {10, 100, 1000}) {
                    shapes.push_back({cols * ratio, cols});
                }
            }
        }
        std::println(stderr,
                     "Eigen {}; compiler {}; repetitions {}; warmups {}; seed {}; Eigen threads {}",
                     EIGEN_VERSION_STRING, EIGENMETRICS_COMPILER, options.repetitions, options.warmups,
                     options.seed, Eigen::nbThreads());
        std::println(stderr, "Sweep {}; BDCSVD switch sizes {}", options.sweep,
                     options.sweep ? "3,8,16,32" : "16");
        std::println("seed,rows,cols,mode,method,trial,time_ms,singular_value_relative_difference,"
                     "reconstruction_relative_error,u_orthogonality_error,v_orthogonality_error");
        for (const auto shape : shapes) {
            const auto seed = options.seed + static_cast<std::uint64_t>(shape.rows) * 1009 +
                              static_cast<std::uint64_t>(shape.cols);
            const auto matrix = make_matrix(shape, seed);
            benchmark<0>(matrix, options, seed, switches);
            benchmark<Eigen::ComputeThinU | Eigen::ComputeThinV>(matrix, options, seed, switches);
            std::println(stderr, "Validated {} x {}", shape.rows, shape.cols);
        }
    } catch (const std::exception& error) {
        std::println(stderr, "Error: {}", error.what());
        return 1;
    }
}
