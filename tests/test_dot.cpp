#include "dot_product.hpp"

#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace {

int g_total = 0;
int g_fail = 0;

void check(bool ok, const char* what, std::size_t n, int threads, double got, double expect) {
    ++g_total;
    if (!ok) {
        ++g_fail;
        std::printf("  FAIL %-14s n=%zu threads=%d got=%.17g expect=%.17g\n", what, n, threads,
                    got, expect);
    }
}

bool close(double got, double ref, double scale) {
    return std::fabs(got - ref) <= 1e-12 * scale + 1e-300;
}

}

int main() {
    const int thread_list[] = {1, 2, 3, 4, 8};
    const std::size_t sizes[] = {0, 1, 2, 7, 100, 1001, 65536, 1000003};

    std::mt19937_64 rng(12345);
    std::uniform_real_distribution<double> U(-1.0, 1.0);
    for (std::size_t n : sizes) {
        std::vector<double> a(n), b(n);
        double scale = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            a[i] = U(rng);
            b[i] = U(rng);
            scale += std::fabs(a[i] * b[i]);
        }
        const double ref = dot_seq(a, b);
        if (n == 0) check(ref == 0.0, "seq(empty)", n, 1, ref, 0.0);

        for (int th : thread_list) {
            const double r1 = dot_reduction(a, b, th);
            const double r2 = dot_atomic(a, b, th);
            check(close(r1, ref, scale), "reduction", n, th, r1, ref);
            check(close(r2, ref, scale), "atomic", n, th, r2, ref);
        }
    }

    for (std::size_t n : {std::size_t(0), std::size_t(5), std::size_t(1000), std::size_t(1000003)}) {
        std::vector<double> ones(n, 1.0), idx(n);
        for (std::size_t i = 0; i < n; ++i) idx[i] = (double)i;
        const double e1 = (double)n;
        const double e2 = n ? (double)n * (double)(n - 1) / 2.0 : 0.0;

        check(dot_seq(ones, ones) == e1, "seq(ones)", n, 1, dot_seq(ones, ones), e1);
        check(dot_seq(idx, ones) == e2, "seq(0..n-1)", n, 1, dot_seq(idx, ones), e2);
        for (int th : thread_list) {
            double v;
            v = dot_reduction(ones, ones, th); check(v == e1, "reduction(ones)", n, th, v, e1);
            v = dot_atomic(ones, ones, th);    check(v == e1, "atomic(ones)", n, th, v, e1);
            v = dot_reduction(idx, ones, th);  check(v == e2, "reduction(0..)", n, th, v, e2);
            v = dot_atomic(idx, ones, th);     check(v == e2, "atomic(0..)", n, th, v, e2);
        }
    }

    std::printf("%d/%d kiem tra PASS\n", g_total - g_fail, g_total);
    return g_fail == 0 ? 0 : 1;
}
