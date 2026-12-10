#include "kmeans.hpp"

#include <iostream>

#ifdef KMEANS_STUB_BUILD

// Chi thay the ban seq con thieu; khong phai ket qua thuat toan.
Result kmeans_seq(const double*, const Config&, const double*) {
    std::cerr << "WARNING: kmeans_seq STUB called; no algorithm executed.\n";
    return Result{};
}
#endif  // KMEANS_STUB_BUILD
