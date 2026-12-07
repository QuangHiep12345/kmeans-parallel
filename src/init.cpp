#include "kmeans.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

void validate_common_inputs(const char* func_name,
                            const double* X,
                            int n,
                            int d,
                            int k,
                            const double* out) {
    if (X == nullptr) {
        throw std::invalid_argument(std::string(func_name) + ": con trỏ X không được là nullptr");
    }
    if (out == nullptr) {
        throw std::invalid_argument(std::string(func_name) + ": con trỏ out không được là nullptr");
    }
    if (n <= 0) {
        throw std::invalid_argument(std::string(func_name) + ": n phải lớn hơn 0");
    }
    if (d <= 0) {
        throw std::invalid_argument(std::string(func_name) + ": d phải lớn hơn 0");
    }
    if (k <= 0) {
        throw std::invalid_argument(std::string(func_name) + ": k phải lớn hơn 0");
    }
    if (k > n) {
        throw std::invalid_argument(std::string(func_name) + ": k không được lớn hơn n");
    }

    const std::size_t n_sz = static_cast<std::size_t>(n);
    const std::size_t d_sz = static_cast<std::size_t>(d);
    const std::size_t k_sz = static_cast<std::size_t>(k);

    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
    if (n_sz > kMaxSize / d_sz || k_sz > kMaxSize / d_sz) {
        throw std::invalid_argument(std::string(func_name) + ": kích thước ma trận bị tràn kiểu size_t");
    }
}

inline double squared_distance(const double* a, const double* b, std::size_t d_sz) noexcept {
    double sum = 0.0;
    for (std::size_t j = 0; j < d_sz; ++j) {
        const double diff = a[j] - b[j];
        sum += diff * diff;
    }
    return sum;
}

}  

void init_random(const double* X, int n, int d, int k, unsigned seed, double* out) {
    validate_common_inputs("init_random", X, n, d, k, out);

    const std::size_t d_sz = static_cast<std::size_t>(d);
    const std::size_t k_sz = static_cast<std::size_t>(k);

    std::mt19937 rng(static_cast<std::mt19937::result_type>(seed));

    std::unordered_set<int> chosen_set;
    chosen_set.reserve(k_sz);

    std::vector<int> chosen_indices;
    chosen_indices.reserve(k_sz);

    for (int j = n - k; j < n; ++j) {
        std::uniform_int_distribution<int> dist(0, j);
        const int t = dist(rng);
        if (chosen_set.insert(t).second) {
            chosen_indices.push_back(t);
        } else {
            chosen_set.insert(j);
            chosen_indices.push_back(j);
        }
    }

    std::shuffle(chosen_indices.begin(), chosen_indices.end(), rng);

    for (std::size_t c = 0; c < k_sz; ++c) {
        const std::size_t idx = static_cast<std::size_t>(chosen_indices[c]);
        std::copy_n(X + idx * d_sz, d_sz, out + c * d_sz);
    }
}

void init_kpp(const double* X, int n, int d, int k, unsigned seed, double* out, int threads) {
    validate_common_inputs("init_kpp", X, n, d, k, out);
    if (threads <= 0) {
        throw std::invalid_argument("init_kpp: threads phải lớn hơn 0");
    }

    const std::size_t n_sz = static_cast<std::size_t>(n);
    const std::size_t d_sz = static_cast<std::size_t>(d);

    std::mt19937 rng(static_cast<std::mt19937::result_type>(seed));

    std::uniform_int_distribution<int> first_dist(0, n - 1);
    const int first_idx = first_dist(rng);

    std::copy_n(X + static_cast<std::size_t>(first_idx) * d_sz, d_sz, out);
    if (k == 1) {
        return;
    }

    std::vector<double> min_dist2(n_sz, std::numeric_limits<double>::infinity());
    std::vector<std::uint8_t> chosen(n_sz, 0);

    chosen[static_cast<std::size_t>(first_idx)] = 1;
    min_dist2[static_cast<std::size_t>(first_idx)] = 0.0;

    constexpr std::size_t kBlockSize = 4096;
    const std::size_t num_blocks_sz = (n_sz + kBlockSize - 1) / kBlockSize;
    const int num_blocks = static_cast<int>(num_blocks_sz);

    std::vector<double> block_sums(num_blocks_sz, 0.0);
    std::vector<int> block_last_positive(num_blocks_sz, -1);

    for (int c = 1; c < k; ++c) {
        const double* prev_centroid = out + static_cast<std::size_t>(c - 1) * d_sz;

#ifdef _OPENMP
#pragma omp parallel for schedule(static) num_threads(threads) if (threads > 1)
#endif
        for (int b = 0; b < num_blocks; ++b) {
            const std::size_t b_sz = static_cast<std::size_t>(b);
            const std::size_t start = b_sz * kBlockSize;
            const std::size_t end = std::min(start + kBlockSize, n_sz);

            double local_sum = 0.0;
            int local_last_pos = -1;

            for (std::size_t i = start; i < end; ++i) {
                if (chosen[i] != 0) {
                    min_dist2[i] = 0.0;
                    continue;
                }

                const double dist2 = squared_distance(X + i * d_sz, prev_centroid, d_sz);
                if (!std::isfinite(dist2)) {
                    local_sum = std::numeric_limits<double>::quiet_NaN();
                    continue;
                }

                if (dist2 < min_dist2[i]) {
                    min_dist2[i] = dist2;
                }

                const double w = min_dist2[i];
                local_sum += w;
                if (w > 0.0) {
                    local_last_pos = static_cast<int>(i);
                }
            }

            block_sums[b_sz] = local_sum;
            block_last_positive[b_sz] = local_last_pos;
        }

        double total = 0.0;
        int last_positive_idx = -1;
        for (std::size_t b_sz = 0; b_sz < num_blocks_sz; ++b_sz) {
            total += block_sums[b_sz];
            if (block_last_positive[b_sz] != -1) {
                last_positive_idx = block_last_positive[b_sz];
            }
        }

        if (!std::isfinite(total)) {
            throw std::invalid_argument(
                "init_kpp: dữ liệu X chứa giá trị không hữu hạn (NaN/Inf) hoặc khoảng cách bị tràn số");
        }

        int next_idx = -1;

        if (total <= 0.0) {
            const int remaining = n - c;
            std::uniform_int_distribution<int> fallback_dist(0, remaining - 1);
            int target_rank = fallback_dist(rng);

            for (std::size_t i = 0; i < n_sz; ++i) {
                if (chosen[i] == 0) {
                    if (target_rank == 0) {
                        next_idx = static_cast<int>(i);
                        break;
                    }
                    --target_rank;
                }
            }
        } else {
            std::uniform_real_distribution<double> u_dist(0.0, total);
            const double threshold = u_dist(rng);

            next_idx = last_positive_idx;
            double cumulative = 0.0;

            for (std::size_t b_sz = 0; b_sz < num_blocks_sz; ++b_sz) {
                const double b_sum = block_sums[b_sz];
                if (b_sum <= 0.0) {
                    continue;
                }

                if (cumulative + b_sum > threshold) {
                    const double local_target = threshold - cumulative;
                    const std::size_t start = b_sz * kBlockSize;
                    const std::size_t end = std::min(start + kBlockSize, n_sz);

                    next_idx = block_last_positive[b_sz];
                    double local_cum = 0.0;
                    for (std::size_t i = start; i < end; ++i) {
                        const double w = min_dist2[i];
                        if (w <= 0.0) {
                            continue;
                        }
                        local_cum += w;
                        if (local_cum > local_target) {
                            next_idx = static_cast<int>(i);
                            break;
                        }
                    }
                    break;
                }

                cumulative += b_sum;
            }
        }

        const std::size_t next_sz = static_cast<std::size_t>(next_idx);
        chosen[next_sz] = 1;
        min_dist2[next_sz] = 0.0;
        std::copy_n(X + next_sz * d_sz, d_sz, out + static_cast<std::size_t>(c) * d_sz);
    }
}
