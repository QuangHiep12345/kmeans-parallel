#include "kmeans.hpp"

#include <omp.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace {

inline double dist2(const double* a, const double* b, int d) {
    double s = 0.0;
    for (int j = 0; j < d; ++j) {
        double t = a[j] - b[j];
        s += t * t;
    }
    return s;
}

inline std::size_t round_up(std::size_t x, std::size_t m) { return (x + m - 1) / m * m; }

constexpr std::size_t kPad = 8;

void assign_step(const double* X, const double* C, int n, int d, int k, int threads,
                 int* labels) {
#pragma omp parallel for num_threads(threads) schedule(runtime)
    for (int i = 0; i < n; ++i) {
        const double* xi = X + (std::size_t)i * d;
        int best = 0;
        double bd = dist2(xi, C, d);
        for (int c = 1; c < k; ++c) {
            double dd = dist2(xi, C + (std::size_t)c * d, d);
            if (dd < bd) {
                bd = dd;
                best = c;
            }
        }
        labels[i] = best;
    }
}

void update_atomic(const double* X, const int* labels, int n, int d, int threads,
                   double* sums, long long* counts) {
#pragma omp parallel for num_threads(threads) schedule(static)
    for (int i = 0; i < n; ++i) {
        const int c = labels[i];
        const double* xi = X + (std::size_t)i * d;
        double* sc = sums + (std::size_t)c * d;
#pragma omp atomic
        counts[c] += 1;
        for (int j = 0; j < d; ++j) {
#pragma omp atomic
            sc[j] += xi[j];
        }
    }
}

void update_critical(const double* X, const int* labels, int n, int d, int threads,
                     double* sums, long long* counts) {
#pragma omp parallel for num_threads(threads) schedule(static)
    for (int i = 0; i < n; ++i) {
        const int c = labels[i];
        const double* xi = X + (std::size_t)i * d;
        double* sc = sums + (std::size_t)c * d;
#pragma omp critical(kmeans_update)
        {
            counts[c] += 1;
            for (int j = 0; j < d; ++j) sc[j] += xi[j];
        }
    }
}

void update_nosync(const double* X, const int* labels, int n, int d, int threads,
                   double* sums, long long* counts) {
#pragma omp parallel for num_threads(threads) schedule(static)
    for (int i = 0; i < n; ++i) {
        const int c = labels[i];
        const double* xi = X + (std::size_t)i * d;
        double* sc = sums + (std::size_t)c * d;
        counts[c] += 1;
        for (int j = 0; j < d; ++j) sc[j] += xi[j];
    }
}

struct LocalBuffers {
    std::size_t sum_stride = 0;
    std::size_t cnt_stride = 0;
    std::vector<double> sums;
    std::vector<long long> counts;

    LocalBuffers(int threads, int d, int k) {
        const std::size_t kd = (std::size_t)k * d;
#ifdef KMEANS_NO_PAD
        sum_stride = kd;
        cnt_stride = (std::size_t)k;
#else
        sum_stride = round_up(kd, kPad) + kPad;
        cnt_stride = round_up((std::size_t)k, kPad) + kPad;
#endif
        sums.assign((std::size_t)threads * sum_stride, 0.0);
        counts.assign((std::size_t)threads * cnt_stride, 0);
    }
};

void update_local_reduce(const double* X, const int* labels, int n, int d, int k,
                         int threads, LocalBuffers& lb, double* sums, long long* counts) {
    const std::size_t kd = (std::size_t)k * d;
    int team = threads;

#pragma omp parallel num_threads(threads)
    {
        const int t = omp_get_thread_num();
#pragma omp single
        team = omp_get_num_threads();

        double* ls = lb.sums.data() + (std::size_t)t * lb.sum_stride;
        long long* lc = lb.counts.data() + (std::size_t)t * lb.cnt_stride;
        std::fill(ls, ls + kd, 0.0);
        std::fill(lc, lc + k, 0LL);

#pragma omp for schedule(static)
        for (int i = 0; i < n; ++i) {
            const int c = labels[i];
            const double* xi = X + (std::size_t)i * d;
            double* sc = ls + (std::size_t)c * d;
            lc[c] += 1;
            for (int j = 0; j < d; ++j) sc[j] += xi[j];
        }

#pragma omp for schedule(static)
        for (std::size_t idx = 0; idx < kd; ++idx) {
            double s = 0.0;
            for (int tt = 0; tt < team; ++tt) s += lb.sums[(std::size_t)tt * lb.sum_stride + idx];
            sums[idx] = s;
        }
#pragma omp for schedule(static)
        for (int c = 0; c < k; ++c) {
            long long s = 0;
            for (int tt = 0; tt < team; ++tt) s += lb.counts[(std::size_t)tt * lb.cnt_stride + c];
            counts[c] = s;
        }
    }
}

double recompute_centroids(const double* sums, const long long* counts, int d, int k,
                           double* C) {
    double shift = 0.0;
    for (int c = 0; c < k; ++c) {
        if (counts[c] <= 0) continue;
        const double inv = 1.0 / (double)counts[c];
        double* cc = C + (std::size_t)c * d;
        const double* sc = sums + (std::size_t)c * d;
        for (int j = 0; j < d; ++j) {
            const double nv = sc[j] * inv;
            const double diff = nv - cc[j];
            shift += diff * diff;
            cc[j] = nv;
        }
    }
    return shift;
}

double compute_inertia(const double* X, const double* C, const int* labels, int n, int d,
                       int threads) {
    double inertia = 0.0;
#pragma omp parallel for num_threads(threads) schedule(static) reduction(+ : inertia)
    for (int i = 0; i < n; ++i) {
        inertia += dist2(X + (std::size_t)i * d, C + (std::size_t)labels[i] * d, d);
    }
    return inertia;
}

}

Result kmeans_omp(const double* X, const Config& cfg, const double* init_centroids) {
    if (X == nullptr) throw std::invalid_argument("kmeans_omp: X is null");
    if (init_centroids == nullptr) throw std::invalid_argument("kmeans_omp: init_centroids is null");
    if (cfg.n <= 0 || cfg.d <= 0 || cfg.k <= 0)
        throw std::invalid_argument("kmeans_omp: n, d, k must be positive");
    if (cfg.max_iter <= 0) throw std::invalid_argument("kmeans_omp: max_iter must be positive");
    if (!std::isfinite(cfg.tol)) throw std::invalid_argument("kmeans_omp: tol must be finite");

    const int n = cfg.n, d = cfg.d, k = cfg.k;
    const int threads = std::max(1, cfg.threads);
    const std::size_t kd = (std::size_t)k * d;

    Result res;
    res.centroids.assign(init_centroids, init_centroids + kd);
    res.labels.assign((std::size_t)n, 0);

    omp_set_schedule(cfg.sched == Schedule::DYNAMIC ? omp_sched_dynamic : omp_sched_static,
                     cfg.chunk);

    std::vector<double> sums(kd);
    std::vector<long long> counts((std::size_t)k);
    LocalBuffers lb(cfg.variant == Variant::LOCAL_REDUCE ? threads : 0, d, k);

    double* C = res.centroids.data();
    int* labels = res.labels.data();

    int it = 0;
    while (it < cfg.max_iter) {
        double t0 = omp_get_wtime();
        assign_step(X, C, n, d, k, threads, labels);
        double t1 = omp_get_wtime();

        if (cfg.variant != Variant::LOCAL_REDUCE) {
            std::fill(sums.begin(), sums.end(), 0.0);
            std::fill(counts.begin(), counts.end(), 0LL);
        }
        switch (cfg.variant) {
            case Variant::ATOMIC:
                update_atomic(X, labels, n, d, threads, sums.data(), counts.data());
                break;
            case Variant::CRITICAL:
                update_critical(X, labels, n, d, threads, sums.data(), counts.data());
                break;
            case Variant::LOCAL_REDUCE:
                update_local_reduce(X, labels, n, d, k, threads, lb, sums.data(), counts.data());
                break;
            case Variant::NO_SYNC:
                update_nosync(X, labels, n, d, threads, sums.data(), counts.data());
                break;
        }
        const double shift = recompute_centroids(sums.data(), counts.data(), d, k, C);
        double t2 = omp_get_wtime();

        res.t_assign += t1 - t0;
        res.t_update += t2 - t1;
        ++it;

        if (cfg.tol >= 0 && shift < cfg.tol) break;
    }

    res.iters = it;
    res.t_compute = res.t_assign + res.t_update;
    res.inertia = compute_inertia(X, C, labels, n, d, threads);
    return res;
}