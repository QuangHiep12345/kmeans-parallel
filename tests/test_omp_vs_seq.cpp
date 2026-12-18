#include "kmeans.hpp"

#ifdef _OPENMP
#include <omp.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr double kFpTol = 1e-9;
constexpr double kTimeTol = 1e-12;

struct TestStats {
    int total = 0;
    int failed = 0;

    void record(bool ok, const std::string& label, const std::string& detail = "") {
        ++total;
        if (!ok) {
            ++failed;
            std::cerr << "  [FAIL] " << label;
            if (!detail.empty()) {
                std::cerr << " -> " << detail;
            }
            std::cerr << "\n";
        }
    }
};

const char* variant_name(Variant v) noexcept {
    switch (v) {
        case Variant::ATOMIC:
            return "ATOMIC";
        case Variant::CRITICAL:
            return "CRITICAL";
        case Variant::LOCAL_REDUCE:
            return "LOCAL_REDUCE";
        case Variant::NO_SYNC:
            return "NO_SYNC";
    }
    return "UNKNOWN";
}

const char* init_name(Init init) noexcept {
    switch (init) {
        case Init::RANDOM:
            return "RANDOM";
        case Init::KPP:
            return "KPP";
    }
    return "UNKNOWN";
}

const char* sched_name(Schedule sched) noexcept {
    switch (sched) {
        case Schedule::STATIC:
            return "STATIC";
        case Schedule::DYNAMIC:
            return "DYNAMIC";
    }
    return "UNKNOWN";
}

struct CompareMetrics {
    bool sizes_ok = true;
    bool finite_ok = true;
    bool labels_in_range = true;
    bool timing_ok = true;
    bool iters_ok = true;
    std::size_t label_mismatches = 0;
    double max_centroid_abs_err = 0.0;
    double max_centroid_rel_err = 0.0;
    double inertia_abs_err = 0.0;
    double inertia_rel_err = 0.0;
    std::string detail;

    bool passed(double tol) const noexcept {
        return sizes_ok && finite_ok && labels_in_range && timing_ok && iters_ok &&
               label_mismatches == 0 && max_centroid_rel_err <= tol && inertia_rel_err <= tol;
    }
};

CompareMetrics compare_results(const Result& got, const Result& ref, int n, int d, int k,
                               double tol) {
    CompareMetrics m;
    const std::size_t n_sz = static_cast<std::size_t>(n);
    const std::size_t kd_sz = static_cast<std::size_t>(k) * static_cast<std::size_t>(d);

    std::ostringstream oss;

    if (got.centroids.size() != kd_sz || got.labels.size() != n_sz) {
        m.sizes_ok = false;
        oss << "sai kích thước kết quả (centroids=" << got.centroids.size() << "/" << kd_sz
            << ", labels=" << got.labels.size() << "/" << n_sz << "); ";
    }

    if (!std::isfinite(got.inertia)) {
        m.finite_ok = false;
        oss << "inertia không hữu hạn; ";
    }
    for (double val : got.centroids) {
        if (!std::isfinite(val)) {
            m.finite_ok = false;
            oss << "centroids chứa NaN/Inf; ";
            break;
        }
    }

    const bool times_finite = std::isfinite(got.t_assign) && std::isfinite(got.t_update) &&
                              std::isfinite(got.t_compute) && std::isfinite(got.t_init) &&
                              std::isfinite(got.t_io) && std::isfinite(got.t_total);
    if (!times_finite || got.t_assign < 0.0 || got.t_update < 0.0 ||
        std::fabs(got.t_compute - (got.t_assign + got.t_update)) > kTimeTol ||
        got.t_init != 0.0 || got.t_io != 0.0 || got.t_total != 0.0) {
        m.timing_ok = false;
        oss << "trường thời gian không hợp lệ (t_assign=" << got.t_assign
            << ", t_update=" << got.t_update << ", t_compute=" << got.t_compute
            << ", t_init=" << got.t_init << ", t_io=" << got.t_io
            << ", t_total=" << got.t_total << "); ";
    }

    if (got.iters != ref.iters) {
        m.iters_ok = false;
        oss << "iters=" << got.iters << " != ref(" << ref.iters << "); ";
    }

    if (m.sizes_ok) {
        for (std::size_t i = 0; i < n_sz; ++i) {
            if (got.labels[i] < 0 || got.labels[i] >= k) {
                m.labels_in_range = false;
            }
            if (got.labels[i] != ref.labels[i]) {
                ++m.label_mismatches;
            }
        }
        if (!m.labels_in_range) {
            oss << "labels ngoài phạm vi [0, " << k << "); ";
        }
        if (m.label_mismatches > 0) {
            oss << "lệch " << m.label_mismatches << "/" << n_sz << " nhãn; ";
        }

        if (m.finite_ok) {
            for (std::size_t idx = 0; idx < kd_sz; ++idx) {
                const double a = got.centroids[idx];
                const double b = ref.centroids[idx];
                const double abs_err = std::fabs(a - b);
                const double scale = std::max(1.0, std::max(std::fabs(a), std::fabs(b)));
                const double rel_err = abs_err / scale;
                m.max_centroid_abs_err = std::max(m.max_centroid_abs_err, abs_err);
                m.max_centroid_rel_err = std::max(m.max_centroid_rel_err, rel_err);
            }
            if (m.max_centroid_rel_err > tol) {
                oss << std::setprecision(6) << std::scientific
                    << "sai số tâm lớn nhất rel=" << m.max_centroid_rel_err
                    << " abs=" << m.max_centroid_abs_err << "; ";
            }
        }
    }

    if (std::isfinite(got.inertia) && std::isfinite(ref.inertia)) {
        m.inertia_abs_err = std::fabs(got.inertia - ref.inertia);
        const double scale =
            std::max(1.0, std::max(std::fabs(got.inertia), std::fabs(ref.inertia)));
        m.inertia_rel_err = m.inertia_abs_err / scale;
        if (m.inertia_rel_err > tol) {
            oss << std::setprecision(6) << std::scientific << "inertia=" << got.inertia
                << " vs ref=" << ref.inertia << " (rel=" << m.inertia_rel_err << "); ";
        }
    } else {
        m.inertia_abs_err = std::numeric_limits<double>::infinity();
        m.inertia_rel_err = std::numeric_limits<double>::infinity();
    }

    m.detail = oss.str();
    return m;
}

void run_group_valid_variants(TestStats& stats) {
    std::cout << "=== Nhóm 1: Đối chiếu ATOMIC / CRITICAL / LOCAL_REDUCE với kmeans_seq ===\n";

    struct DatasetSpec {
        const char* name;
        int n;
        int d;
        int k;
        double sigma;
        unsigned seed;
        int fixed_iters;
    };

    const DatasetSpec datasets[] = {
        {"nho_le (n=17, d=3, k=3)", 17, 3, 3, 0.5, 101U, 10},
        {"vua_1 (n=10000, d=8, k=8)", 10000, 8, 8, 0.8, 2026U, 10},
        {"vua_2 (n=5000, d=16, k=16)", 5000, 16, 16, 0.8, 777U, 8},
    };

    const Variant valid_variants[] = {
        Variant::ATOMIC,
        Variant::CRITICAL,
        Variant::LOCAL_REDUCE,
    };
    const Init inits[] = {Init::RANDOM, Init::KPP};
    const int thread_counts[] = {1, 2, 4, 8};

    struct SchedSpec {
        Schedule sched;
        int chunk;
    };
    const SchedSpec sched_specs[] = {
        {Schedule::STATIC, 0},
        {Schedule::STATIC, 64},
        {Schedule::DYNAMIC, 0},
        {Schedule::DYNAMIC, 64},
    };

    const int before_total = stats.total;
    const int before_failed = stats.failed;

    for (const auto& ds : datasets) {
        const std::size_t n_sz = static_cast<std::size_t>(ds.n);
        const std::size_t d_sz = static_cast<std::size_t>(ds.d);
        const std::size_t k_sz = static_cast<std::size_t>(ds.k);

        std::vector<double> X(n_sz * d_sz);
        gen_blobs(X.data(), nullptr, ds.n, ds.d, ds.k, ds.sigma, ds.seed);

        for (Init init_mode : inits) {
            std::vector<double> init_centroids(k_sz * d_sz);
            if (init_mode == Init::RANDOM) {
                init_random(X.data(), ds.n, ds.d, ds.k, ds.seed + 1U, init_centroids.data());
            } else {
                init_kpp(X.data(), ds.n, ds.d, ds.k, ds.seed + 1U, init_centroids.data(), 1);
            }

            struct StopMode {
                const char* name;
                double tol;
                int max_iter;
                bool expect_exact_iters;
            };
            const StopMode stop_modes[] = {
                {"hoi_tu(tol=1e-8)", 1e-8, 300, false},
                {"co_dinh(tol=-1)", -1.0, ds.fixed_iters, true},
            };

            for (const auto& sm : stop_modes) {
                Config ref_cfg;
                ref_cfg.n = ds.n;
                ref_cfg.d = ds.d;
                ref_cfg.k = ds.k;
                ref_cfg.max_iter = sm.max_iter;
                ref_cfg.tol = sm.tol;
                ref_cfg.init = init_mode;
                ref_cfg.seed = ds.seed;

                const Result ref = kmeans_seq(X.data(), ref_cfg, init_centroids.data());

                if (sm.expect_exact_iters) {
                    std::ostringstream lbl;
                    lbl << ds.name << " | seq | " << init_name(init_mode) << " | " << sm.name;
                    stats.record(ref.iters == sm.max_iter, lbl.str(),
                                 "seq không chạy đúng max_iter khi tol < 0");
                }

                for (Variant var : valid_variants) {
                    for (int th : thread_counts) {
                        for (const auto& sc : sched_specs) {
                            Config cfg = ref_cfg;
                            cfg.variant = var;
                            cfg.threads = th;
                            cfg.sched = sc.sched;
                            cfg.chunk = sc.chunk;

                            const Result got = kmeans_omp(X.data(), cfg, init_centroids.data());
                            const CompareMetrics cm =
                                compare_results(got, ref, ds.n, ds.d, ds.k, kFpTol);

                            std::ostringstream lbl;
                            lbl << ds.name << " | " << variant_name(var) << " | "
                                << init_name(init_mode) << " | " << sm.name << " | th=" << th
                                << " | " << sched_name(sc.sched) << "(" << sc.chunk << ")";

                            bool ok = cm.passed(kFpTol);
                            std::string detail = cm.detail;
                            if (sm.expect_exact_iters && got.iters != sm.max_iter) {
                                ok = false;
                                detail += "omp không chạy đúng max_iter khi tol < 0; ";
                            }
                            stats.record(ok, lbl.str(), detail);
                        }
                    }
                }
            }
        }
    }

    const int grp_total = stats.total - before_total;
    const int grp_failed = stats.failed - before_failed;
    std::cout << "  Kết quả Nhóm 1: " << (grp_total - grp_failed) << "/" << grp_total
              << " kiểm tra đạt.\n\n";
}

void run_group_edge_cases(TestStats& stats) {
    std::cout << "=== Nhóm 2: Kiểm tra ca biên (cụm rỗng, hòa khoảng cách, bất biến đầu vào) ===\n";

    const Variant valid_variants[] = {
        Variant::ATOMIC,
        Variant::CRITICAL,
        Variant::LOCAL_REDUCE,
    };
    const int thread_counts[] = {1, 2, 4, 8};
    const Schedule schedules[] = {Schedule::STATIC, Schedule::DYNAMIC};

    const int before_total = stats.total;
    const int before_failed = stats.failed;

    // 2.1. Ca cụm rỗng (count[c] == 0): giữ nguyên tâm cụm cũ
    {
        const int n = 64;
        const int d = 4;
        const int k = 4;
        std::vector<double> X(static_cast<std::size_t>(n) * static_cast<std::size_t>(d), 0.0);

        // 32 điểm quanh (0,0,0,0), 32 điểm quanh (20,20,20,20)
        for (int i = 0; i < 32; ++i) {
            const double off = static_cast<double>(i % 4) * 0.25;
            const std::size_t base = static_cast<std::size_t>(i) * static_cast<std::size_t>(d);
            X[base + 0] = off;
            X[base + 1] = -off;
            X[base + 2] = 0.5 * off;
            X[base + 3] = -0.5 * off;
        }
        for (int i = 32; i < 64; ++i) {
            const double off = static_cast<double>(i % 4) * 0.25;
            const std::size_t base = static_cast<std::size_t>(i) * static_cast<std::size_t>(d);
            X[base + 0] = 20.0 + off;
            X[base + 1] = 20.0 - off;
            X[base + 2] = 20.0 + 0.5 * off;
            X[base + 3] = 20.0 - 0.5 * off;
        }

        // Cụm 1 và cụm 3 đặt rất xa để chắc chắn rỗng (count == 0)
        const std::vector<double> init_centroids = {
            1.0,    1.0,    1.0,    1.0,      // Cụm 0: hút nhóm 1
            1000.0, -1000.0, 500.0, -500.0,   // Cụm 1: rỗng
            19.0,   19.0,   19.0,   19.0,     // Cụm 2: hút nhóm 2
            -2000.0, 2000.0, -1500.0, 1500.0  // Cụm 3: rỗng
        };

        Config ref_cfg;
        ref_cfg.n = n;
        ref_cfg.d = d;
        ref_cfg.k = k;
        ref_cfg.max_iter = 20;
        ref_cfg.tol = 1e-8;

        const Result ref = kmeans_seq(X.data(), ref_cfg, init_centroids.data());

        // Xác nhận cụm 1 và cụm 3 thực sự rỗng trong bản chuẩn
        int count_c1 = 0;
        int count_c3 = 0;
        for (int lbl : ref.labels) {
            if (lbl == 1) ++count_c1;
            if (lbl == 3) ++count_c3;
        }
        stats.record(count_c1 == 0 && count_c3 == 0, "cum_rong | xác nhận cụm 1 & 3 rỗng ở seq",
                     "cụm thử nghiệm không rỗng như thiết kế");

        for (Variant var : valid_variants) {
            for (int th : thread_counts) {
                for (Schedule sc : schedules) {
                    Config cfg = ref_cfg;
                    cfg.variant = var;
                    cfg.threads = th;
                    cfg.sched = sc;

                    const Result got = kmeans_omp(X.data(), cfg, init_centroids.data());
                    const CompareMetrics cm = compare_results(got, ref, n, d, k, kFpTol);

                    bool empty_preserved = true;
                    for (int c : {1, 3}) {
                        for (int j = 0; j < d; ++j) {
                            const std::size_t idx =
                                static_cast<std::size_t>(c) * static_cast<std::size_t>(d) +
                                static_cast<std::size_t>(j);
                            if (got.centroids[idx] != init_centroids[idx]) {
                                empty_preserved = false;
                            }
                        }
                    }

                    std::ostringstream lbl;
                    lbl << "cum_rong | " << variant_name(var) << " | th=" << th << " | "
                        << sched_name(sc);
                    std::string detail = cm.detail;
                    if (!empty_preserved) {
                        detail += "tâm cụm rỗng không được giữ nguyên; ";
                    }
                    stats.record(cm.passed(kFpTol) && empty_preserved, lbl.str(), detail);
                }
            }
        }
    }

    // 2.2. Ca hòa khoảng cách (tie-breaking): tọa độ nhị phân chính xác -> chọn chỉ số cụm nhỏ nhất
    {
        const int d = 2;
        const int k = 4;
        const std::vector<double> init_centroids = {
            0.0, 0.0,  // c = 0
            4.0, 0.0,  // c = 1
            0.0, 4.0,  // c = 2
            4.0, 4.0   // c = 3
        };

        // Lặp mẫu nhiều lần (n = 80) để các luồng OpenMP thực sự chia đều công việc
        struct TieSample {
            double x;
            double y;
            int expected_c;
        };
        const TieSample pattern[] = {
            {2.0, 0.0, 0},  // cách đều c=0 và c=1 (dist2=4) -> chọn 0
            {0.0, 2.0, 0},  // cách đều c=0 và c=2 (dist2=4) -> chọn 0
            {2.0, 2.0, 0},  // cách đều cả 4 tâm (dist2=8) -> chọn 0
            {4.0, 2.0, 1},  // cách đều c=1 và c=3 (dist2=4) -> chọn 1
            {2.0, 4.0, 2},  // cách đều c=2 và c=3 (dist2=4) -> chọn 2
            {0.0, 0.0, 0},  // trùng tâm 0 -> chọn 0
            {4.0, 0.0, 1},  // trùng tâm 1 -> chọn 1
            {0.0, 4.0, 2},  // trùng tâm 2 -> chọn 2
            {4.0, 4.0, 3},  // trùng tâm 3 -> chọn 3
            {3.0, 4.0, 3},  // gần tâm 3 nhất (dist2=1) -> chọn 3
        };
        constexpr int kRepeat = 8;
        constexpr int kPatternLen = static_cast<int>(sizeof(pattern) / sizeof(pattern[0]));
        const int n = kPatternLen * kRepeat;

        std::vector<double> X(static_cast<std::size_t>(n) * static_cast<std::size_t>(d));
        std::vector<int> expected_labels_iter1(static_cast<std::size_t>(n));
        for (int r = 0; r < kRepeat; ++r) {
            for (int p = 0; p < kPatternLen; ++p) {
                const std::size_t i = static_cast<std::size_t>(r * kPatternLen + p);
                X[i * 2 + 0] = pattern[p].x;
                X[i * 2 + 1] = pattern[p].y;
                expected_labels_iter1[i] = pattern[p].expected_c;
            }
        }

        // Bước 1: chạy đúng 1 vòng (max_iter=1, tol=-1) để kiểm tra tie-breaking trực tiếp với tâm đầu
        Config cfg_iter1;
        cfg_iter1.n = n;
        cfg_iter1.d = d;
        cfg_iter1.k = k;
        cfg_iter1.max_iter = 1;
        cfg_iter1.tol = -1.0;

        const Result ref1 = kmeans_seq(X.data(), cfg_iter1, init_centroids.data());
        stats.record(ref1.labels == expected_labels_iter1,
                     "hoa_khoang_cach(1 vong) | seq khớp nhãn kỳ vọng",
                     "kmeans_seq không chọn chỉ số cụm nhỏ nhất khi hòa");

        // Bước 2: chạy nhiều vòng để kiểm tra hội tụ khớp giữa omp và seq
        Config cfg_multi = cfg_iter1;
        cfg_multi.max_iter = 20;
        cfg_multi.tol = 1e-8;
        const Result ref_multi = kmeans_seq(X.data(), cfg_multi, init_centroids.data());

        for (Variant var : valid_variants) {
            for (int th : thread_counts) {
                for (Schedule sc : schedules) {
                    Config cfg1 = cfg_iter1;
                    cfg1.variant = var;
                    cfg1.threads = th;
                    cfg1.sched = sc;

                    const Result got1 = kmeans_omp(X.data(), cfg1, init_centroids.data());
                    const CompareMetrics cm1 = compare_results(got1, ref1, n, d, k, kFpTol);

                    std::ostringstream lbl1;
                    lbl1 << "hoa_khoang_cach(1 vong) | " << variant_name(var) << " | th=" << th
                         << " | " << sched_name(sc);
                    const bool tie_ok = cm1.passed(kFpTol) && (got1.labels == expected_labels_iter1);
                    stats.record(tie_ok, lbl1.str(), cm1.detail);

                    Config cfgm = cfg_multi;
                    cfgm.variant = var;
                    cfgm.threads = th;
                    cfgm.sched = sc;

                    const Result gotm = kmeans_omp(X.data(), cfgm, init_centroids.data());
                    const CompareMetrics cmm = compare_results(gotm, ref_multi, n, d, k, kFpTol);

                    std::ostringstream lblm;
                    lblm << "hoa_khoang_cach(nhieu vong) | " << variant_name(var)
                         << " | th=" << th << " | " << sched_name(sc);
                    stats.record(cmm.passed(kFpTol), lblm.str(), cmm.detail);
                }
            }
        }
    }

    // 2.3. Ca không thay đổi dữ liệu đầu vào X và init_centroids
    {
        const int n = 256;
        const int d = 6;
        const int k = 4;
        std::vector<double> X(static_cast<std::size_t>(n) * static_cast<std::size_t>(d));
        std::vector<double> init_centroids(static_cast<std::size_t>(k) *
                                           static_cast<std::size_t>(d));
        gen_blobs(X.data(), nullptr, n, d, k, 0.8, 303U);
        init_kpp(X.data(), n, d, k, 304U, init_centroids.data(), 1);

        const std::vector<double> X_orig = X;
        const std::vector<double> C_orig = init_centroids;

        const Variant all_variants[] = {
            Variant::ATOMIC,
            Variant::CRITICAL,
            Variant::LOCAL_REDUCE,
            Variant::NO_SYNC,
        };

        for (Variant var : all_variants) {
            Config cfg;
            cfg.n = n;
            cfg.d = d;
            cfg.k = k;
            cfg.max_iter = 5;
            cfg.tol = -1.0;
            cfg.threads = 4;
            cfg.variant = var;

            (void)kmeans_omp(X.data(), cfg, init_centroids.data());

            const bool unchanged = (X == X_orig) && (init_centroids == C_orig);
            std::ostringstream lbl;
            lbl << "bat_bien_dau_vao | " << variant_name(var);
            stats.record(unchanged, lbl.str(), "X hoặc init_centroids bị ghi đè");
        }
    }

    const int grp_total = stats.total - before_total;
    const int grp_failed = stats.failed - before_failed;
    std::cout << "  Kết quả Nhóm 2: " << (grp_total - grp_failed) << "/" << grp_total
              << " kiểm tra đạt.\n\n";
}

void run_group_nosync_race(TestStats& stats) {
    std::cout << "=== Nhóm 3: Chứng minh race condition với Variant::NO_SYNC ===\n";

    const int n = 100000;
    const int d = 4;
    const int k = 2;
    const int max_iter = 10;
    const int trials = 20;
    const int thread_counts[] = {4, 8};

    std::vector<double> X(static_cast<std::size_t>(n) * static_cast<std::size_t>(d));
    std::vector<double> init_centroids(static_cast<std::size_t>(k) * static_cast<std::size_t>(d));
    gen_blobs(X.data(), nullptr, n, d, k, 0.8, 9999U);
    init_kpp(X.data(), n, d, k, 10000U, init_centroids.data(), 1);

    Config ref_cfg;
    ref_cfg.n = n;
    ref_cfg.d = d;
    ref_cfg.k = k;
    ref_cfg.max_iter = max_iter;
    ref_cfg.tol = -1.0;
    ref_cfg.init = Init::KPP;

    const Result ref = kmeans_seq(X.data(), ref_cfg, init_centroids.data());

    int max_hw_threads = 1;
#ifdef _OPENMP
    max_hw_threads = omp_get_max_threads();
#endif

    std::cout << "  Kịch bản: n=" << n << ", d=" << d << ", k=" << k
              << ", max_iter=" << max_iter << ", tol=-1.0, số lần lặp/mức=" << trials
              << " (omp_get_max_threads=" << max_hw_threads << ")\n";
    std::cout << "  +---------+-------------+----------+--------------+--------------------+--------------------+\n";
    std::cout << "  | Threads | Số lần sai  | NaN/Inf  | Lệch nhãn max| Max |Δcentroid|    | Max |Δinertia|     |\n";
    std::cout << "  +---------+-------------+----------+--------------+--------------------+--------------------+\n";

    int total_mismatches = 0;

    for (int th : thread_counts) {
        int mismatch_runs = 0;
        int nan_inf_runs = 0;
        std::size_t max_label_diff = 0;
        double worst_centroid_abs = 0.0;
        double worst_inertia_abs = 0.0;

        for (int t = 0; t < trials; ++t) {
            Config cfg = ref_cfg;
            cfg.variant = Variant::NO_SYNC;
            cfg.threads = th;
            cfg.sched = Schedule::STATIC;
            cfg.chunk = 0;

            const Result got = kmeans_omp(X.data(), cfg, init_centroids.data());
            const CompareMetrics cm = compare_results(got, ref, n, d, k, kFpTol);

            if (!cm.finite_ok) {
                ++nan_inf_runs;
            }
            if (!cm.passed(kFpTol)) {
                ++mismatch_runs;
            }
            max_label_diff = std::max(max_label_diff, cm.label_mismatches);
            if (std::isfinite(cm.max_centroid_abs_err)) {
                worst_centroid_abs = std::max(worst_centroid_abs, cm.max_centroid_abs_err);
            }
            if (std::isfinite(cm.inertia_abs_err)) {
                worst_inertia_abs = std::max(worst_inertia_abs, cm.inertia_abs_err);
            }
        }

        total_mismatches += mismatch_runs;

        std::ostringstream ratio;
        ratio << mismatch_runs << "/" << trials;

        std::cout << "  | " << std::setw(7) << th << " | " << std::setw(11) << ratio.str()
                  << " | " << std::setw(8) << nan_inf_runs << " | " << std::setw(12)
                  << max_label_diff << " | " << std::setw(18) << std::scientific
                  << std::setprecision(4) << worst_centroid_abs << " | " << std::setw(18)
                  << std::scientific << std::setprecision(4) << worst_inertia_abs << " |\n";
        std::cout << std::defaultfloat;
    }

    std::cout << "  +---------+-------------+----------+--------------+--------------------+--------------------+\n";

    if (max_hw_threads >= 2) {
        std::ostringstream detail;
        detail << "NO_SYNC không ghi nhận lần sai nào trong " << (trials * 2)
               << " lần chạy dù có " << max_hw_threads << " luồng phần cứng";
        stats.record(total_mismatches > 0, "NO_SYNC | chứng minh race condition xảy ra (>0 lần sai)",
                     detail.str());
        if (total_mismatches > 0) {
            std::cout << "  => Đã chứng minh race condition trên NO_SYNC (" << total_mismatches
                      << "/" << (trials * 2) << " lần chạy bị sai so với kmeans_seq).\n\n";
        }
    } else {
        std::cout << "  [CẢNH BÁO] Môi trường chỉ có 1 luồng (omp_get_max_threads="
                  << max_hw_threads << "), bỏ qua khẳng định NO_SYNC > 0 để tránh lỗi giả.\n\n";
    }
}

}  // namespace

int main() {
    TestStats stats;

    run_group_valid_variants(stats);
    run_group_edge_cases(stats);
    run_group_nosync_race(stats);

    std::cout << "=====================================================================\n";
    std::cout << "TỔNG KẾT test_omp_vs_seq: " << (stats.total - stats.failed) << "/"
              << stats.total << " kiểm tra ĐẠT";
    if (stats.failed > 0) {
        std::cout << " (" << stats.failed << " THẤT BẠI)";
    }
    std::cout << "\n=====================================================================\n";

    return stats.failed == 0 ? 0 : 1;
}
