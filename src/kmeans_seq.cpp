#include "kmeans.hpp"
#include "timer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

inline double squared_distance(const double* a, const double* b, std::size_t d_sz) noexcept {
    double sum = 0.0;
    for (std::size_t j = 0; j < d_sz; ++j) {
        const double diff = a[j] - b[j];
        sum += diff * diff;
    }
    return sum;
}

}  // namespace

Result kmeans_seq(const double* X, const Config& cfg, const double* init_centroids) {
    if (X == nullptr) {
        throw std::invalid_argument("kmeans_seq: con trỏ X không được là nullptr");
    }
    if (init_centroids == nullptr) {
        throw std::invalid_argument("kmeans_seq: con trỏ init_centroids không được là nullptr");
    }
    if (cfg.n <= 0) {
        throw std::invalid_argument("kmeans_seq: n phải lớn hơn 0");
    }
    if (cfg.d <= 0) {
        throw std::invalid_argument("kmeans_seq: d phải lớn hơn 0");
    }
    if (cfg.k <= 0) {
        throw std::invalid_argument("kmeans_seq: k phải lớn hơn 0");
    }
    if (cfg.max_iter <= 0) {
        throw std::invalid_argument("kmeans_seq: max_iter phải lớn hơn 0");
    }
    if (!std::isfinite(cfg.tol)) {
        throw std::invalid_argument("kmeans_seq: tol phải là số hữu hạn");
    }

    const std::size_t n_sz = static_cast<std::size_t>(cfg.n);
    const std::size_t d_sz = static_cast<std::size_t>(cfg.d);
    const std::size_t k_sz = static_cast<std::size_t>(cfg.k);

    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
    if (n_sz > kMaxSize / d_sz || k_sz > kMaxSize / d_sz) {
        throw std::invalid_argument("kmeans_seq: kích thước ma trận bị tràn kiểu size_t");
    }

    const std::size_t kd_sz = k_sz * d_sz;

    Result res;
    res.centroids.assign(init_centroids, init_centroids + kd_sz);
    res.labels.resize(n_sz);

    std::vector<double> sums(kd_sz, 0.0);
    std::vector<std::size_t> counts(k_sz, 0);

    double* const centroids = res.centroids.data();
    int* const labels = res.labels.data();
    double* const sums_ptr = sums.data();
    std::size_t* const counts_ptr = counts.data();

    Timer timer;

    for (int iter = 1; iter <= cfg.max_iter; ++iter) {
        // Bước 1: Gán cụm 
        timer.start();
        for (std::size_t i = 0; i < n_sz; ++i) {
            const double* const xi = X + i * d_sz;
            int best_c = 0;
            double best_dist2 = squared_distance(xi, centroids, d_sz);

            for (std::size_t c = 1; c < k_sz; ++c) {
                const double dist2 = squared_distance(xi, centroids + c * d_sz, d_sz);
                if (dist2 < best_dist2) {
                    best_dist2 = dist2;
                    best_c = static_cast<int>(c);
                }
            }
            labels[i] = best_c;
        }
        res.t_assign += timer.elapsed();

        // Bước 2: Cập nhật tâm 
        timer.start();
        std::fill(sums.begin(), sums.end(), 0.0);
        std::fill(counts.begin(), counts.end(), std::size_t{0});

        for (std::size_t i = 0; i < n_sz; ++i) {
            const std::size_t c = static_cast<std::size_t>(labels[i]);
            ++counts_ptr[c];

            const double* const xi = X + i * d_sz;
            double* const sum_c = sums_ptr + c * d_sz;
            for (std::size_t j = 0; j < d_sz; ++j) {
                sum_c[j] += xi[j];
            }
        }

        double shift_sq = 0.0;
        for (std::size_t c = 0; c < k_sz; ++c) {
            const std::size_t cnt = counts_ptr[c];
            if (cnt == 0) {
                // Cụm rỗng: giữ nguyên tọa độ tâm cũ, độ dịch chuyển bằng 0
                continue;
            }

            const double cnt_d = static_cast<double>(cnt);
            double* const mu_c = centroids + c * d_sz;
            const double* const sum_c = sums_ptr + c * d_sz;

            for (std::size_t j = 0; j < d_sz; ++j) {
                const double new_val = sum_c[j] / cnt_d;
                const double diff = new_val - mu_c[j];
                shift_sq += diff * diff;
                mu_c[j] = new_val;
            }
        }
        res.t_update += timer.elapsed();

        res.iters = iter;
        if (cfg.tol >= 0.0 && shift_sq < cfg.tol) {
            break;
        }
    }

    // Tính inertia cuối cùng sau vòng lặp (không tính vào t_assign / t_update)
    double inertia = 0.0;
    for (std::size_t i = 0; i < n_sz; ++i) {
        const std::size_t c = static_cast<std::size_t>(labels[i]);
        inertia += squared_distance(X + i * d_sz, centroids + c * d_sz, d_sz);
    }
    res.inertia = inertia;

    res.t_compute = res.t_assign + res.t_update;
    res.t_init = 0.0;
    res.t_io = 0.0;
    res.t_total = 0.0;

    return res;
}
