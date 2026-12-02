#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <exception>
#include <format>
#include <fstream>
#include <map>
#include <print>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace {
using Key = std::tuple<int, int, std::string, std::string>;
constexpr auto accuracy_fields =
    std::array{"singular_value_relative_difference", "reconstruction_relative_error",
               "u_orthogonality_error", "v_orthogonality_error"};

struct Results {
    std::map<Key, std::vector<double>> medians;
    std::map<std::string_view, double> errors;
    int runs = 0;
    int measurements = 0;
};

struct Crossover {
    int last_jacobi = 0;
    int first_bdc = 0;
    int sustained_bdc = 0;
};

auto median(std::vector<double> values) -> double {
    std::ranges::sort(values);
    const auto middle = values.size() / 2;
    return (values[middle] + values[(values.size() - 1) / 2]) / 2.0;
}

auto load_run(Results& results, const char* path) -> void {
    auto input = std::ifstream{path};
    auto line = std::string{};
    if (!std::getline(input, line) || !line.starts_with("seed,rows,cols,")) {
        throw std::runtime_error(std::format("Cannot read benchmark CSV: {}", path));
    }
    auto samples = std::map<Key, std::vector<double>>{};
    while (std::getline(input, line)) {
        auto row = std::istringstream{line};
        auto fields = std::array<std::string, 11>{};
        for (auto& field : fields) {
            if (!std::getline(row, field, ',')) {
                throw std::runtime_error("Incomplete CSV row");
            }
        }
        const auto rows = std::stoi(fields[1]);
        const auto cols = std::stoi(fields[2]);
        const auto elapsed = std::stod(fields[6]);
        if (cols <= 0 || rows < cols || !std::isfinite(elapsed) || elapsed <= 0) {
            throw std::runtime_error("Invalid dimensions or timing");
        }
        samples[{cols, rows, fields[3], fields[4]}].push_back(elapsed);
        ++results.measurements;
        for (auto i = std::size_t{0}; i < accuracy_fields.size(); ++i) {
            if (fields[i + 7] != "NA") {
                const auto error = std::stod(fields[i + 7]);
                if (!std::isfinite(error) || error < 0 || error > 1e-10) {
                    throw std::runtime_error("Accuracy check failed");
                }
                auto& maximum = results.errors[accuracy_fields[i]];
                maximum = std::max(maximum, error);
            }
        }
    }
    if (input.bad() || samples.empty()) {
        throw std::runtime_error("Unreadable or empty benchmark run");
    }
    for (const auto& [key, values] : samples) {
        results.medians[key].push_back(median(values));
    }
    ++results.runs;
}

auto width(int value) -> std::string {
    return value == 0 ? "none" : std::to_string(value);
}

auto summarize(const Results& results) -> void {
    auto crossovers = std::map<std::tuple<int, std::string, int>, Crossover>{};
    auto lines = std::vector<std::string>{};
    for (const auto& [key, times] : results.medians) {
        if (times.size() != static_cast<std::size_t>(results.runs)) {
            throw std::runtime_error("Runs contain different cases");
        }
        const auto& [cols, rows, mode, method] = key;
        if (method == "JacobiSVD") {
            continue;
        }
        const auto size = method == "BDCSVD" ? 16 : std::stoi(method.substr(7));
        const auto& jacobi = results.medians.at({cols, rows, mode, "JacobiSVD"});
        if (jacobi.size() != times.size()) {
            throw std::runtime_error("Missing paired JacobiSVD measurements");
        }
        auto ratios = std::vector<double>(times.size());
        for (auto i = std::size_t{0}; i < times.size(); ++i) {
            ratios[i] = jacobi[i] / times[i];
        }
        const auto [minimum, maximum] = std::ranges::minmax(ratios);
        const auto j = median(jacobi);
        const auto b = median(times);
        lines.push_back(std::format(
            "| {} × {} | {} | {} | {:.6f} | {:.6f} | {:.3f}× | {:.3f}–{:.3f}× | {} |", rows, cols,
            mode, size, j, b, j / b, minimum, maximum, cols < size ? "yes" : "no"));
        if (cols >= size) {
            auto& point = crossovers[{rows / cols, mode, size}];
            if (maximum <= 0.95) {
                point.last_jacobi = cols;
            }
            if (minimum >= 1.0 / 0.95) {
                if (point.first_bdc == 0)
                    point.first_bdc = cols;
                if (point.sustained_bdc == 0)
                    point.sustained_bdc = cols;
            } else {
                point.sustained_bdc = 0;
            }
        }
    }
    std::println("Only active BDCSVD cases (columns >= switch size) enter the crossover table.");
    std::println("A clear win requires at least 5% lower time in every process run.\n");
    std::println("| Aspect | Mode | Switch | Last clear Jacobi win | First clear BDC win | "
                 "Sustained BDC win through max width |");
    std::println("| ---: | --- | ---: | ---: | ---: | ---: |");
    for (const auto& [key, point] : crossovers) {
        const auto& [ratio, mode, size] = key;
        std::println("| {}:1 | {} | {} | {} | {} | {} |", ratio, mode, size,
                     width(point.last_jacobi), width(point.first_bdc), width(point.sustained_bdc));
    }
    std::println("\nAll times in milliseconds. Speedup is Jacobi/BDC. Fallback means BDCSVD used "
                 "JacobiSVD directly.\n");
    std::println("| Rows × columns | Mode | Switch | Jacobi ms | BDC ms | Speedup | Paired speedup "
                 "range | Fallback |");
    std::println("| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |");
    for (const auto& line : lines)
        std::println("{}", line);
    std::println("\nMeasurements: {}; process runs: {}.\n", results.measurements, results.runs);
    for (const auto& [field, value] : results.errors) {
        std::println("- Maximum `{}`: {:.6e}", field, value);
    }
}
}

auto main(int argc, char* argv[]) -> int {
    try {
        if (argc < 2) {
            throw std::invalid_argument("Usage: svd_summary run_1.csv [run_2.csv ...]");
        }
        auto results = Results{};
        for (auto i = 1; i < argc; ++i)
            load_run(results, argv[i]);
        summarize(results);
    } catch (const std::exception& error) {
        std::println(stderr, "Error: {}", error.what());
        return 1;
    }
}
