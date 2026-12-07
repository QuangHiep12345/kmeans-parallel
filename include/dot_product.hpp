#pragma once

#include <vector>

double dot_seq(const std::vector<double>& a, const std::vector<double>& b);

double dot_reduction(const std::vector<double>& a,
                     const std::vector<double>& b,
                     int threads);

double dot_atomic(const std::vector<double>& a,
                  const std::vector<double>& b,
                  int threads);
