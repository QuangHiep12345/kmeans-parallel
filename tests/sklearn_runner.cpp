#include "kmeans.hpp"

#include <omp.h>

#include <cmath>
#include <exception>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>
#include <string>
#include <vector>

// Test-only stdin protocol: n d k max_iter, X row-major, fixed initial centers.
int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::invalid_argument("expected variant and threads");
        const std::string variant = argv[1];
        Config cfg;
        cfg.threads = std::stoi(argv[2]);
        cfg.tol = -1;  // Compare converged solution, not stopping iteration count.
        if (cfg.threads <= 0) throw std::invalid_argument("threads must be positive");
        if (variant == "atomic") cfg.variant = Variant::ATOMIC;
        else if (variant == "critical") cfg.variant = Variant::CRITICAL;
        else if (variant == "local") cfg.variant = Variant::LOCAL_REDUCE;
        else if (variant != "seq") throw std::invalid_argument("invalid variant");
        std::cin.imbue(std::locale::classic());
        std::cout.imbue(std::locale::classic());
        if (!(std::cin >> cfg.n >> cfg.d >> cfg.k >> cfg.max_iter) ||
            cfg.n <= 0 || cfg.d <= 0 || cfg.k <= 0 || cfg.k > cfg.n || cfg.max_iter <= 0) {
            throw std::invalid_argument("invalid test dimensions");
        }
        std::vector<double> data(static_cast<std::size_t>(cfg.n) * cfg.d);
        std::vector<double> initial(static_cast<std::size_t>(cfg.k) * cfg.d);
        for (auto* values : {&data, &initial}) {
            for (double& value : *values) {
                if (!(std::cin >> value) || !std::isfinite(value)) {
                    throw std::invalid_argument("invalid test data");
                }
            }
        }
        omp_set_dynamic(0);
        const Result result = variant == "seq"
            ? kmeans_seq(data.data(), cfg, initial.data())
            : kmeans_omp(data.data(), cfg, initial.data());
        std::cout << std::setprecision(17) << result.inertia << ' ' << result.iters << '\n';
        for (int label : result.labels) std::cout << label << ' ';
        std::cout << '\n';
        for (double value : result.centroids) std::cout << value << ' ';
        std::cout << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
