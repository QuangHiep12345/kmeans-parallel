#include "kmeans.hpp"

#include <cmath>
#include <exception>
#include <iostream>
#include <vector>

namespace {

constexpr double kTolerance = 1e-12;  // Sai so tuyet doi.
int failures = 0;

#define CHECK(condition)                                                   \
    do {                                                                   \
        if (!(condition)) {                                                \
            std::cerr << "  CHECK failed at line " << __LINE__ << ": "       \
                      << #condition << '\n';                               \
            ++failures;                                                    \
        }                                                                  \
    } while (false)

bool close(double actual, double expected) {
    return std::isfinite(actual) && std::abs(actual - expected) <= kTolerance;
}

void run_case(const char* name, int d, const std::vector<double>& data,
              const std::vector<double>& initial,
              const std::vector<int>& expected_labels,
              const std::vector<double>& expected_centroids,
              double expected_inertia) {
    const int failures_before = failures;
    // Ca nay on dinh sau lan cap nhat dau; thu ca mot vong va hoi tu.
    for (int max_iter : {1, 100}) {
        try {
            Config cfg;
            cfg.n = static_cast<int>(expected_labels.size());
            cfg.d = d;
            cfg.k = static_cast<int>(initial.size()) / d;
            cfg.max_iter = max_iter;
            cfg.tol = kTolerance;
            cfg.threads = 1;

            const Result result = kmeans_seq(data.data(), cfg, initial.data());
            CHECK(result.labels == expected_labels);
            CHECK(result.centroids.size() == expected_centroids.size());
            if (result.centroids.size() == expected_centroids.size()) {
                for (std::size_t i = 0; i < expected_centroids.size(); ++i) {
                    CHECK(close(result.centroids[i], expected_centroids[i]));
                }
            }
            CHECK(close(result.inertia, expected_inertia));
        } catch (const std::exception& error) {
            std::cerr << "  " << name << " max_iter=" << max_iter
                      << " exception: " << error.what() << '\n';
            ++failures;
        } catch (...) {
            std::cerr << "  " << name << ": unknown exception\n";
            ++failures;
        }
    }
    std::cout << name << ": "
              << (failures == failures_before ? "PASS" : "FAIL") << '\n';
}

}  // namespace

int main() {
    // A: mu0=(0+2)/2=1; mu1=(10+12)/2=11.
    // SSE=(0-1)^2+(2-1)^2+(10-11)^2+(12-11)^2=4.
    run_case("A: 1D", 1, {0, 2, 10, 12}, {0, 10},
             {0, 0, 1, 1}, {1, 11}, 4);

    // B: ca ba diem vao cum 0; mu0=(0+1+2)/3=1.
    // Cum 1 rong => giu mu1=100; SSE=1+0+1=2, khong NaN.
    run_case("B: empty cluster", 1, {0, 1, 2}, {1, 100},
             {0, 0, 0}, {1, 100}, 2);

    // C: diem 5 co dist^2=25 toi ca hai tam => chon cum 0.
    // mu0=(0+5)/2=2.5; mu1=10; SSE=6.25+6.25+0=12.5.
    run_case("C: equal distance", 1, {0, 5, 10}, {0, 10},
             {0, 0, 1}, {2.5, 10}, 12.5);

    // D: mu0=((0+0)/2,(0+2)/2)=(0,1); mu1=(4,1).
    // Moi diem cach tam cua no 1 => SSE=1+1+1+1=4.
    run_case("D: 2D", 2, {0, 0, 0, 2, 4, 0, 4, 2}, {0, 0, 4, 0},
             {0, 0, 1, 1}, {0, 1, 4, 1}, 4);

    return failures == 0 ? 0 : 1;
}
