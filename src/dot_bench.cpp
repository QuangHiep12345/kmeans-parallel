#include "dot_product.hpp"
#include "timer.hpp"

#include <omp.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr double kRelErrorLimit = 1e-9;
volatile double result_sink = 0.0;

struct Options {
    std::size_t size = 0;
    int threads = 0;
    int run_id = 0;
    std::uint64_t seed = 0;
    std::string out = "results/raw_dot.csv";
};

void print_usage(std::ostream& os, const char* program) {
    os << "Usage: " << program
       << " --size N --threads P --run-id R --seed S [--out PATH]\n";
}

std::uint64_t parse_uint64(const std::string& text, const std::string& name) {
    if (text.empty() || text.front() == '-') {
        throw std::invalid_argument(name + " must be a non-negative integer");
    }

    std::size_t consumed = 0;
    unsigned long long value = 0;
    try {
        value = std::stoull(text, &consumed, 10);
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid value for " + name + ": " + text);
    }
    if (consumed != text.size()) {
        throw std::invalid_argument("invalid value for " + name + ": " + text);
    }
    return static_cast<std::uint64_t>(value);
}

Options parse_options(int argc, char* argv[]) {
    Options options;
    bool have_size = false;
    bool have_threads = false;
    bool have_run_id = false;
    bool have_seed = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help") {
            print_usage(std::cout, argv[0]);
            std::exit(0);
        }
        if (i + 1 >= argc) {
            throw std::invalid_argument("missing value after " + arg);
        }

        const std::string value = argv[++i];
        if (arg == "--size") {
            const std::uint64_t parsed = parse_uint64(value, arg);
            if (parsed == 0 ||
                parsed > static_cast<std::uint64_t>(
                             std::numeric_limits<std::ptrdiff_t>::max())) {
                throw std::invalid_argument("--size must be in [1, PTRDIFF_MAX]");
            }
            options.size = static_cast<std::size_t>(parsed);
            have_size = true;
        } else if (arg == "--threads") {
            const std::uint64_t parsed = parse_uint64(value, arg);
            if (parsed == 0 ||
                parsed > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
                throw std::invalid_argument("--threads must be in [1, INT_MAX]");
            }
            options.threads = static_cast<int>(parsed);
            have_threads = true;
        } else if (arg == "--run-id") {
            const std::uint64_t parsed = parse_uint64(value, arg);
            if (parsed == 0 ||
                parsed > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
                throw std::invalid_argument("--run-id must be in [1, INT_MAX]");
            }
            options.run_id = static_cast<int>(parsed);
            have_run_id = true;
        } else if (arg == "--seed") {
            options.seed = parse_uint64(value, arg);
            have_seed = true;
        } else if (arg == "--out") {
            if (value.empty()) {
                throw std::invalid_argument("--out must not be empty");
            }
            options.out = value;
        } else {
            throw std::invalid_argument("unknown option: " + arg);
        }
    }

    if (!have_size || !have_threads || !have_run_id || !have_seed) {
        throw std::invalid_argument(
            "--size, --threads, --run-id and --seed are required");
    }
    return options;
}

double relative_error(double value, double reference) {
    const double difference = std::abs(value - reference);
    return reference == 0.0 ? difference : difference / std::abs(reference);
}

struct Measurement {
    const char* variant;
    int threads;
    double time_s;
    double result;
    double rel_error;
};

template <typename Function>
Measurement measure(const char* variant,
                    int threads,
                    double reference,
                    Function&& function) {
    Timer timer;
    timer.start();
    const double result = function();
    const double time_s = timer.elapsed();
    result_sink = result;

    return {variant, threads, time_s, result, relative_error(result, reference)};
}

bool file_is_empty(const std::string& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    return !input || input.tellg() == std::streampos(0);
}

void write_measurement(std::ostream& os,
                       const Measurement& measurement,
                       const Options& options) {
    os << measurement.variant << ',' << options.size << ',' << measurement.threads
       << ',' << options.run_id << ',' << measurement.time_s << ','
       << measurement.result << ',' << measurement.rel_error << '\n';
}

void warn_if_inaccurate(const Measurement& measurement) {
    if (measurement.rel_error > kRelErrorLimit) {
        std::cerr << "Warning: " << measurement.variant
                  << " relative error exceeds " << kRelErrorLimit << ": "
                  << std::setprecision(17) << measurement.rel_error << '\n';
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const Options options = parse_options(argc, argv);
        omp_set_dynamic(0);

        // Sinh tuan tu de moi so thread nhan dung cung du lieu tu cung seed.
        // Khoi tao nam ngoai pham vi do; khong ep first-touch song song.
        std::vector<double> a(options.size);
        std::vector<double> b(options.size);
        std::mt19937_64 generator(options.seed);
        std::uniform_real_distribution<double> distribution(0.0, 1.0);
        for (std::size_t i = 0; i < options.size; ++i) {
            a[i] = distribution(generator);
            b[i] = distribution(generator);
        }

        // Lam nong rieng tung variant, khong ghi vao CSV.
        result_sink = dot_seq(a, b);
        result_sink = dot_reduction(a, b, options.threads);
        result_sink = dot_atomic(a, b, options.threads);

        Measurement seq = measure("seq", 1, 0.0, [&] { return dot_seq(a, b); });
        seq.rel_error = 0.0;
        const Measurement reduction =
            measure("reduction", options.threads, seq.result,
                    [&] { return dot_reduction(a, b, options.threads); });
        const Measurement atomic =
            measure("atomic", options.threads, seq.result,
                    [&] { return dot_atomic(a, b, options.threads); });

        warn_if_inaccurate(reduction);
        warn_if_inaccurate(atomic);

        const bool write_header = file_is_empty(options.out);
        std::ofstream output(options.out, std::ios::app);
        if (!output) {
            std::cerr << "Error: cannot open output file: " << options.out << '\n';
            return 2;
        }

        output << std::setprecision(17);
        if (write_header) {
            output << "variant,n,threads,run,time_s,result,rel_error\n";
        }
        write_measurement(output, seq, options);
        write_measurement(output, reduction, options);
        write_measurement(output, atomic, options);
        if (!output) {
            std::cerr << "Error: failed while writing output file: " << options.out
                      << '\n';
            return 3;
        }

        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        print_usage(std::cerr, argv[0]);
        return 1;
    }
}
