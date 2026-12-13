#include "io.hpp"
#include "kmeans.hpp"
#include "timer.hpp"

#include <omp.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <locale>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace {

struct Options {
    Config cfg;
    std::string variant = "seq";
    std::string schedule = "static";
    std::filesystem::path out = "results/raw_kmeans.csv";
    int run = 1;
};

void usage() {
    std::cout << "Usage: kmeans --n N --d D --k K [options]\n"
              << "  --init random|kpp       (default kpp)\n"
              << "  --variant seq|atomic|critical|local|nosync (default seq)\n"
              << "  --threads P            (default 1; seq requires 1)\n"
              << "  --seed S               (default 42)\n"
              << "  --max-iter I           (default 300)\n"
              << "  --tol T                (default 1e-8; negative disables early stop)\n"
              << "  --schedule static|dynamic (default static; seq requires static)\n"
              << "  --chunk C              (default 0; seq requires 0)\n"
              << "  --run-id R             (default 1)\n"
              << "  --out PATH             (default results/raw_kmeans.csv)\n"
              << "  --help\n"
              << "nosync is diagnostic only: stderr output, no CSV.\n"
              << "Generated Gaussian blobs: sigma=1.0; same seed for data and init.\n"
              << "t_io=0 (generated data); t_total ends before CSV serialization.\n";
}

unsigned long long integer(const std::string& value, const std::string& option,
                           unsigned long long maximum) {
    if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos) {
        throw std::invalid_argument(option + " requires an unsigned decimal integer");
    }
    std::size_t used = 0;
    const auto result = std::stoull(value, &used);
    if (used != value.size() || result > maximum) {
        throw std::invalid_argument(option + " is out of range");
    }
    return result;
}

Options parse(int argc, char** argv) {
    Options options;
    std::set<std::string> seen;
    for (int i = 1; i < argc; ++i) {
        const std::string key = argv[i];
        if (!seen.insert(key).second) {
            throw std::invalid_argument("duplicate option: " + key);
        }
        if (i + 1 == argc) {
            throw std::invalid_argument("missing value for " + key);
        }
        const std::string value = argv[++i];
        auto as_int = [&] {
            return static_cast<int>(integer(value, key, std::numeric_limits<int>::max()));
        };
        if (key == "--n") options.cfg.n = as_int();
        else if (key == "--d") options.cfg.d = as_int();
        else if (key == "--k") options.cfg.k = as_int();
        else if (key == "--threads") options.cfg.threads = as_int();
        else if (key == "--max-iter") options.cfg.max_iter = as_int();
        else if (key == "--chunk") options.cfg.chunk = as_int();
        else if (key == "--run-id") options.run = as_int();
        else if (key == "--seed") {
            options.cfg.seed = static_cast<unsigned>(integer(
                value, key, std::numeric_limits<unsigned>::max()));
        } else if (key == "--tol") {
            std::size_t used = 0;
            options.cfg.tol = std::stod(value, &used);
            if (used != value.size() || !std::isfinite(options.cfg.tol)) {
                throw std::invalid_argument("--tol requires a finite number");
            }
        } else if (key == "--init") {
            if (value == "random") options.cfg.init = Init::RANDOM;
            else if (value == "kpp") options.cfg.init = Init::KPP;
            else throw std::invalid_argument("--init must be random or kpp");
        } else if (key == "--variant") {
            options.variant = value;
            if (value == "atomic") options.cfg.variant = Variant::ATOMIC;
            else if (value == "critical") options.cfg.variant = Variant::CRITICAL;
            else if (value == "local") options.cfg.variant = Variant::LOCAL_REDUCE;
            else if (value == "nosync") options.cfg.variant = Variant::NO_SYNC;
            else if (value != "seq") throw std::invalid_argument("invalid --variant");
        } else if (key == "--schedule") {
            options.schedule = value;
            if (value == "static") options.cfg.sched = Schedule::STATIC;
            else if (value == "dynamic") options.cfg.sched = Schedule::DYNAMIC;
            else throw std::invalid_argument("--schedule must be static or dynamic");
        } else if (key == "--out") {
            if (value.empty()) throw std::invalid_argument("--out must not be empty");
            options.out = std::filesystem::u8path(value);
        } else throw std::invalid_argument("unknown option: " + key);
    }
    const Config& cfg = options.cfg;
    if (cfg.n <= 0 || cfg.d <= 0 || cfg.k <= 0 || cfg.k > cfg.n ||
        cfg.threads <= 0 || cfg.max_iter <= 0 || options.run <= 0) {
        throw std::invalid_argument("require n,d,k,threads,max-iter,run-id > 0 and k <= n");
    }
    if (options.variant == "seq" && cfg.threads != 1) {
        throw std::invalid_argument("seq requires --threads 1");
    }
    if (options.variant == "seq" && (cfg.sched != Schedule::STATIC || cfg.chunk != 0)) {
        throw std::invalid_argument("seq requires --schedule static and --chunk 0");
    }
    return options;
}

std::size_t elements(int rows, int columns) {
    const auto r = static_cast<std::size_t>(rows);
    const auto c = static_cast<std::size_t>(columns);
    if (r > std::vector<double>().max_size() / c) {
        throw std::length_error("matrix exceeds vector capacity");
    }
    return r * c;
}

}  // namespace

int main(int argc, char** argv) {
    try {
#ifdef _WIN32
        // Lay CLI UTF-16 truc tiep de bao toan duong dan Unicode tren MinGW.
        int wide_argc = 0;
        LPWSTR* wide_argv = CommandLineToArgvW(GetCommandLineW(), &wide_argc);
        if (!wide_argv) throw std::runtime_error("cannot decode command line");
        std::vector<std::string> utf8_arguments;
        for (int i = 0; i < wide_argc; ++i) {
            const int length = WideCharToMultiByte(CP_UTF8, 0, wide_argv[i], -1,
                                                   nullptr, 0, nullptr, nullptr);
            std::string argument(static_cast<std::size_t>(length), '\0');
            WideCharToMultiByte(CP_UTF8, 0, wide_argv[i], -1, argument.data(),
                                length, nullptr, nullptr);
            argument.pop_back();
            utf8_arguments.push_back(argument);
        }
        LocalFree(wide_argv);
        std::vector<char*> utf8_argv;
        for (auto& argument : utf8_arguments) utf8_argv.push_back(argument.data());
        argc = wide_argc;
        argv = utf8_argv.data();
#endif
        for (int i = 1; i < argc; ++i) {
            if (std::string(argv[i]) == "--help") { usage(); return 0; }
        }
        const Options options = parse(argc, argv);
        const Config& cfg = options.cfg;
        omp_set_dynamic(0);
        omp_set_num_threads(cfg.threads);
        // kmeans_omp tu dat schedule cho vong lap schedule(runtime).

        Timer total;
        total.start();
        std::vector<double> data(elements(cfg.n, cfg.d));
        std::vector<int> true_labels(static_cast<std::size_t>(cfg.n));
        gen_blobs(data.data(), true_labels.data(), cfg.n, cfg.d, cfg.k, 1.0, cfg.seed);
        std::vector<double> centroids(elements(cfg.k, cfg.d));
        Timer init;
        init.start();
        if (cfg.init == Init::RANDOM) {
            init_random(data.data(), cfg.n, cfg.d, cfg.k, cfg.seed, centroids.data());
        } else {
            // Mot thread de tam dau khong phu thuoc so thread benchmark.
            init_kpp(data.data(), cfg.n, cfg.d, cfg.k, cfg.seed, centroids.data(), 1);
        }
        const double t_init = init.elapsed();
        Result result = options.variant == "seq"
            ? kmeans_seq(data.data(), cfg, centroids.data())
            : kmeans_omp(data.data(), cfg, centroids.data());
        result.t_init = t_init;
        result.t_io = 0.0;  // Du lieu sinh trong RAM, khong doc file.
        result.t_total = total.elapsed();

        if (options.variant == "nosync") {
            std::cerr << "WARNING: nosync diagnostic only; CSV output disabled.\n"
                      << "iters=" << result.iters << " inertia=" << result.inertia << '\n';
            return 0;
        }
        const bool header = !std::filesystem::exists(options.out) ||
                            std::filesystem::file_size(options.out) == 0;
        std::ofstream output(options.out, std::ios::app);
        if (!output) throw std::runtime_error("cannot open --out file");
        output.imbue(std::locale::classic());
        if (header) print_csv_header(output);
        print_csv_row(output, options.variant, options.schedule, cfg, result, options.run);
        output.flush();
        if (!output) throw std::runtime_error("failed to write --out file");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
