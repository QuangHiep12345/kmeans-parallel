#pragma once

#include "kmeans.hpp"

#include <ostream>
#include <string>
#include <vector>

bool load_bin(const std::string& path, std::vector<double>& X, int& n, int& d);

bool save_bin(const std::string& path, const double* X, int n, int d);

bool load_csv(const std::string& path, std::vector<double>& X, int& n, int& d);

bool save_csv(const std::string& path, const double* X, int n, int d);

void print_csv_header(std::ostream& os);

void print_csv_row(std::ostream& os,
                   const std::string& variant_name,
                   const std::string& sched_name,
                   const Config& cfg,
                   const Result& r,
                   int run);