#pragma once

#include <omp.h>

class Timer {
public:
    // Dat lai moc bat dau. Co the goi nhieu lan.
    void start() noexcept {
        start_time_ = omp_get_wtime();
        started_ = true;
    }

    // Tra ve so giay tu lan start() gan nhat, khong dung dong ho.
    // Tra ve 0.0 neu chua goi start().
    [[nodiscard]] double elapsed() const noexcept {
        return started_ ? omp_get_wtime() - start_time_ : 0.0;
    }

private:
    double start_time_ = 0.0;
    bool started_ = false;
};
