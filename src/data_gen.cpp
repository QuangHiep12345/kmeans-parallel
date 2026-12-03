#include "kmeans.hpp"

#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

void gen_blobs(double* X, int* true_label, int n, int d, int k, double sigma, unsigned seed) {
    if (X == nullptr) {
        throw std::invalid_argument("gen_blobs: con trỏ X không được là nullptr");
    }
    if (n <= 0) {
        throw std::invalid_argument("gen_blobs: n phải lớn hơn 0");
    }
    if (d <= 0) {
        throw std::invalid_argument("gen_blobs: d phải lớn hơn 0");
    }
    if (k <= 0) {
        throw std::invalid_argument("gen_blobs: k phải lớn hơn 0");
    }
    if (!std::isfinite(sigma) || sigma < 0.0) {
        throw std::invalid_argument("gen_blobs: sigma phải là số hữu hạn và không âm");
    }

    const std::size_t n_sz = static_cast<std::size_t>(n);
    const std::size_t d_sz = static_cast<std::size_t>(d);
    const std::size_t k_sz = static_cast<std::size_t>(k);

    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
    if (k_sz > kMaxSize / d_sz || n_sz > kMaxSize / d_sz) {
        throw std::invalid_argument("gen_blobs: kích thước ma trận bị tràn kiểu size_t");
    }

    std::mt19937 rng(static_cast<std::mt19937::result_type>(seed));

    constexpr double kCenterMin = -10.0;
    constexpr double kCenterMax = 10.0;
    constexpr int kMaxCenterAttempts = 32;
    const double target_min_dist_sq = 16.0 * static_cast<double>(d);

    std::uniform_real_distribution<double> center_dist(kCenterMin, kCenterMax);

    std::vector<double> centers(k_sz * d_sz);
    std::vector<double> candidate(d_sz);
    std::vector<double> best_candidate(d_sz);

    for (std::size_t c = 0; c < k_sz; ++c) {
        if (c == 0) {
            for (std::size_t j = 0; j < d_sz; ++j) {
                centers[j] = center_dist(rng);
            }
            continue;
        }

        double best_min_dist_sq = -1.0;

        for (int attempt = 0; attempt < kMaxCenterAttempts; ++attempt) {
            for (std::size_t j = 0; j < d_sz; ++j) {
                candidate[j] = center_dist(rng);
            }

            double min_dist_sq = std::numeric_limits<double>::infinity();
            for (std::size_t prev = 0; prev < c; ++prev) {
                const std::size_t prev_offset = prev * d_sz;
                double dist_sq = 0.0;
                for (std::size_t j = 0; j < d_sz; ++j) {
                    const double diff = candidate[j] - centers[prev_offset + j];
                    dist_sq += diff * diff;
                }
                if (dist_sq < min_dist_sq) {
                    min_dist_sq = dist_sq;
                }
            }

            if (min_dist_sq > best_min_dist_sq) {
                best_min_dist_sq = min_dist_sq;
                best_candidate = candidate;
            }

            if (min_dist_sq >= target_min_dist_sq) {
                break;
            }
        }

        const std::size_t center_offset = c * d_sz;
        for (std::size_t j = 0; j < d_sz; ++j) {
            centers[center_offset + j] = best_candidate[j];
        }
    }

    std::uniform_int_distribution<int> cluster_dist(0, k - 1);
    const bool add_noise = (sigma > 0.0);
    std::normal_distribution<double> noise_dist(0.0, add_noise ? sigma : 1.0);

    for (std::size_t i = 0; i < n_sz; ++i) {
        const int c = cluster_dist(rng);
        if (true_label != nullptr) {
            true_label[i] = c;
        }

        const std::size_t center_offset = static_cast<std::size_t>(c) * d_sz;
        const std::size_t row_offset = i * d_sz;
        for (std::size_t j = 0; j < d_sz; ++j) {
            const double coord = centers[center_offset + j];
            X[row_offset + j] = add_noise ? (coord + noise_dist(rng)) : coord;
        }
    }
}
