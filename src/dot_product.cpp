#include "dot_product.hpp"

#include <cstddef>
#include <stdexcept>

namespace {

void validate_inputs(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("dot product vectors must have the same size");
    }
}

void validate_threads(int threads) {
    if (threads <= 0) {
        throw std::invalid_argument("thread count must be positive");
    }
}

}  // namespace

double dot_seq(const std::vector<double>& a, const std::vector<double>& b) {
    validate_inputs(a, b);

    double sum = 0.0;
    const auto n = static_cast<std::ptrdiff_t>(a.size());
    for (std::ptrdiff_t i = 0; i < n; ++i) {
        sum += a[static_cast<std::size_t>(i)] * b[static_cast<std::size_t>(i)];
    }
    return sum;
}

double dot_reduction(const std::vector<double>& a,
                     const std::vector<double>& b,
                     int threads) {
    validate_inputs(a, b);
    validate_threads(threads);

    double sum = 0.0;
    const auto n = static_cast<std::ptrdiff_t>(a.size());

#pragma omp parallel for num_threads(threads) reduction(+:sum) schedule(static)
    for (std::ptrdiff_t i = 0; i < n; ++i) {
        sum += a[static_cast<std::size_t>(i)] * b[static_cast<std::size_t>(i)];
    }
    return sum;
}

double dot_atomic(const std::vector<double>& a,
                  const std::vector<double>& b,
                  int threads) {
    validate_inputs(a, b);
    validate_threads(threads);

    double sum = 0.0;
    const auto n = static_cast<std::ptrdiff_t>(a.size());

#pragma omp parallel for num_threads(threads) schedule(static)
    for (std::ptrdiff_t i = 0; i < n; ++i) {
        const double product =
            a[static_cast<std::size_t>(i)] * b[static_cast<std::size_t>(i)];

        // Atomic o moi vong lap la chu y de do chi phi dong bo.
#pragma omp atomic update
        sum += product;
    }
    return sum;
}
