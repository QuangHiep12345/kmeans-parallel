#include "io.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <ios>
#include <limits>
#include <locale>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr std::size_t kIoChunkBytes = 64ULL * 1024ULL * 1024ULL;  // 64 MiB

static_assert(
    kIoChunkBytes <= static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()),
    "kIoChunkBytes must fit in std::streamsize");

bool compute_matrix_size(int n, int d, std::size_t& elem_count, std::size_t& byte_count) noexcept {
    if (n <= 0 || d <= 0) {
        return false;
    }

    const std::size_t n_sz = static_cast<std::size_t>(n);
    const std::size_t d_sz = static_cast<std::size_t>(d);
    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();

    if (n_sz > kMaxSize / d_sz) {
        return false;
    }
    const std::size_t elems = n_sz * d_sz;

    if (elems > kMaxSize / sizeof(double)) {
        return false;
    }

    elem_count = elems;
    byte_count = elems * sizeof(double);
    return true;
}

bool write_all(std::ofstream& ofs, const char* data, std::size_t bytes) {
    std::size_t offset = 0;
    while (offset < bytes) {
        const std::size_t chunk = std::min(bytes - offset, kIoChunkBytes);
        ofs.write(data + offset, static_cast<std::streamsize>(chunk));
        if (!ofs) {
            return false;
        }
        offset += chunk;
    }
    return true;
}

bool read_all(std::ifstream& ifs, char* data, std::size_t bytes) {
    std::size_t offset = 0;
    while (offset < bytes) {
        const std::size_t chunk = std::min(bytes - offset, kIoChunkBytes);
        ifs.read(data + offset, static_cast<std::streamsize>(chunk));
        if (!ifs || static_cast<std::size_t>(ifs.gcount()) != chunk) {
            return false;
        }
        offset += chunk;
    }
    return true;
}

bool is_blank_line(const std::string& line) noexcept {
    for (char ch : line) {
        if (ch != ' ' && ch != '\t') {
            return false;
        }
    }
    return true;
}

bool is_valid_decimal_float(const char* s, std::size_t len) noexcept {
    if (len == 0) {
        return false;
    }

    std::size_t i = 0;
    if (s[i] == '+' || s[i] == '-') {
        ++i;
        if (i == len) {
            return false;
        }
    }

    bool has_digits = false;
    while (i < len && s[i] >= '0' && s[i] <= '9') {
        has_digits = true;
        ++i;
    }

    if (i < len && s[i] == '.') {
        ++i;
        while (i < len && s[i] >= '0' && s[i] <= '9') {
            has_digits = true;
            ++i;
        }
    }

    if (!has_digits) {
        return false;
    }

    if (i < len && (s[i] == 'e' || s[i] == 'E')) {
        ++i;
        if (i < len && (s[i] == '+' || s[i] == '-')) {
            ++i;
        }
        bool has_exp_digits = false;
        while (i < len && s[i] >= '0' && s[i] <= '9') {
            has_exp_digits = true;
            ++i;
        }
        if (!has_exp_digits) {
            return false;
        }
    }

    return i == len;
}

bool parse_strict_double(const std::string& line,
                         std::size_t start,
                         std::size_t end,
                         double& out) {
    while (start < end && (line[start] == ' ' || line[start] == '\t')) {
        ++start;
    }
    while (end > start && (line[end - 1] == ' ' || line[end - 1] == '\t')) {
        --end;
    }

    const std::size_t len = end - start;
    if (!is_valid_decimal_float(line.data() + start, len)) {
        return false;
    }

    char stack_buf[128];
    std::string heap_buf;
    const char* cstr = nullptr;
    if (len < sizeof(stack_buf)) {
        std::memcpy(stack_buf, line.data() + start, len);
        stack_buf[len] = '\0';
        cstr = stack_buf;
    } else {
        heap_buf.assign(line.data() + start, len);
        cstr = heap_buf.c_str();
    }

    errno = 0;
    char* endptr = nullptr;
    const double val = std::strtod(cstr, &endptr);
    if (endptr != cstr + len || !std::isfinite(val)) {
        return false;
    }

    out = val;
    return true;
}

const char* init_to_string(Init init) noexcept {
    switch (init) {
        case Init::RANDOM:
            return "random";
        case Init::KPP:
            return "kpp";
    }
    return "unknown";
}

class OstreamStateGuard {
public:
    explicit OstreamStateGuard(std::ostream& stream)
        : os_(stream), flags_(stream.flags()), precision_(stream.precision()) {}

    ~OstreamStateGuard() {
        os_.flags(flags_);
        os_.precision(precision_);
    }

    OstreamStateGuard(const OstreamStateGuard&) = delete;
    OstreamStateGuard& operator=(const OstreamStateGuard&) = delete;

private:
    std::ostream& os_;
    std::ios::fmtflags flags_;
    std::streamsize precision_;
};

}  // namespace

bool save_bin(const std::string& path, const double* X, int n, int d) {
    if (X == nullptr) {
        return false;
    }

    if constexpr (sizeof(int) > sizeof(std::int32_t)) {
        if (n > static_cast<int>(std::numeric_limits<std::int32_t>::max()) ||
            d > static_cast<int>(std::numeric_limits<std::int32_t>::max())) {
            return false;
        }
    }

    std::size_t elem_count = 0;
    std::size_t payload_bytes = 0;
    if (!compute_matrix_size(n, d, elem_count, payload_bytes)) {
        return false;
    }

    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        return false;
    }

    const std::int32_t header[2] = {
        static_cast<std::int32_t>(n),
        static_cast<std::int32_t>(d)
    };
    if (!write_all(ofs, reinterpret_cast<const char*>(header), sizeof(header))) {
        return false;
    }
    if (!write_all(ofs, reinterpret_cast<const char*>(X), payload_bytes)) {
        return false;
    }

    ofs.flush();
    if (!ofs) {
        return false;
    }
    ofs.close();
    return static_cast<bool>(ofs);
}

bool load_bin(const std::string& path, std::vector<double>& X, int& n, int& d) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        return false;
    }

    constexpr std::size_t kHeaderBytes = 2 * sizeof(std::int32_t);
    const std::streampos end_pos = ifs.tellg();
    if (end_pos < 0) {
        return false;
    }
    const std::streamoff file_size_off = static_cast<std::streamoff>(end_pos);
    if (file_size_off < static_cast<std::streamoff>(kHeaderBytes)) {
        return false;
    }
    const std::uint64_t file_size = static_cast<std::uint64_t>(file_size_off);

    ifs.seekg(0, std::ios::beg);
    if (!ifs) {
        return false;
    }

    std::int32_t header[2] = {0, 0};
    if (!read_all(ifs, reinterpret_cast<char*>(header), sizeof(header))) {
        return false;
    }

    const std::int32_t raw_n = header[0];
    const std::int32_t raw_d = header[1];
    if (raw_n <= 0 || raw_d <= 0) {
        return false;
    }

    if constexpr (sizeof(int) < sizeof(std::int32_t)) {
        if (raw_n > static_cast<std::int32_t>(std::numeric_limits<int>::max()) ||
            raw_d > static_cast<std::int32_t>(std::numeric_limits<int>::max())) {
            return false;
        }
    }

    const int parsed_n = static_cast<int>(raw_n);
    const int parsed_d = static_cast<int>(raw_d);

    std::size_t elem_count = 0;
    std::size_t payload_bytes = 0;
    if (!compute_matrix_size(parsed_n, parsed_d, elem_count, payload_bytes)) {
        return false;
    }

    const std::uint64_t payload_bytes_u64 = static_cast<std::uint64_t>(payload_bytes);
    const std::uint64_t header_bytes_u64 = static_cast<std::uint64_t>(kHeaderBytes);
    if (payload_bytes_u64 > std::numeric_limits<std::uint64_t>::max() - header_bytes_u64) {
        return false;
    }
    const std::uint64_t expected_size = header_bytes_u64 + payload_bytes_u64;
    if (file_size != expected_size) {
        return false;
    }

    std::vector<double> tmp;
    if (elem_count > tmp.max_size()) {
        return false;
    }
    try {
        tmp.resize(elem_count);
    } catch (const std::bad_alloc&) {
        return false;
    }

    if (!read_all(ifs, reinterpret_cast<char*>(tmp.data()), payload_bytes)) {
        return false;
    }
    if (ifs.peek() != std::ifstream::traits_type::eof()) {
        return false;
    }

    X = std::move(tmp);
    n = parsed_n;
    d = parsed_d;
    return true;
}

bool save_csv(const std::string& path, const double* X, int n, int d) {
    if (X == nullptr) {
        return false;
    }

    std::size_t elem_count = 0;
    std::size_t byte_count = 0;
    if (!compute_matrix_size(n, d, elem_count, byte_count)) {
        return false;
    }

    std::ofstream ofs(path, std::ios::trunc);
    if (!ofs.is_open()) {
        return false;
    }

    ofs.imbue(std::locale::classic());
    ofs << std::defaultfloat << std::setprecision(17);

    const std::size_t n_sz = static_cast<std::size_t>(n);
    const std::size_t d_sz = static_cast<std::size_t>(d);

    for (std::size_t i = 0; i < n_sz; ++i) {
        const std::size_t row_offset = i * d_sz;
        for (std::size_t j = 0; j < d_sz; ++j) {
            if (j > 0) {
                ofs << ',';
            }
            ofs << X[row_offset + j];
        }
        ofs << '\n';
        if (!ofs) {
            return false;
        }
    }

    ofs.flush();
    if (!ofs) {
        return false;
    }
    ofs.close();
    return static_cast<bool>(ofs);
}

bool load_csv(const std::string& path, std::vector<double>& X, int& n, int& d) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        return false;
    }

    std::vector<double> tmp;
    std::vector<double> row_vals;
    std::size_t rows = 0;
    std::size_t cols = 0;
    bool seen_trailing_blank = false;

    const std::size_t kMaxInt = static_cast<std::size_t>(std::numeric_limits<int>::max());
    const std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();

    std::string line;
    while (std::getline(ifs, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (is_blank_line(line)) {
            if (rows == 0) {
                return false;
            }
            seen_trailing_blank = true;
            continue;
        }

        if (seen_trailing_blank) {
            return false;
        }

        row_vals.clear();
        std::size_t pos = 0;
        while (true) {
            const std::size_t comma = line.find(',', pos);
            const std::size_t end = (comma == std::string::npos) ? line.size() : comma;

            double val = 0.0;
            if (!parse_strict_double(line, pos, end, val)) {
                return false;
            }
            row_vals.push_back(val);

            if (comma == std::string::npos) {
                break;
            }
            pos = comma + 1;
        }

        if (rows == 0) {
            cols = row_vals.size();
            if (cols == 0 || cols > kMaxInt) {
                return false;
            }
        } else if (row_vals.size() != cols) {
            return false;
        }

        if (rows >= kMaxInt || tmp.size() > kMaxSize - cols || tmp.size() + cols > tmp.max_size()) {
            return false;
        }

        try {
            tmp.insert(tmp.end(), row_vals.begin(), row_vals.end());
        } catch (const std::bad_alloc&) {
            return false;
        }
        ++rows;
    }

    if (ifs.bad() || !ifs.eof()) {
        return false;
    }
    if (rows == 0 || cols == 0) {
        return false;
    }

    X = std::move(tmp);
    n = static_cast<int>(rows);
    d = static_cast<int>(cols);
    return true;
}

void print_csv_header(std::ostream& os) {
    os << "variant,init,n,d,k,threads,schedule,chunk,seed,run,iters,inertia,"
          "t_init,t_io,t_assign,t_update,t_compute,t_total\n";
}

void print_csv_row(std::ostream& os,
                   const std::string& variant_name,
                   const std::string& sched_name,
                   const Config& cfg,
                   const Result& r,
                   int run) {
    const OstreamStateGuard state_guard(os);

    os << std::dec << std::defaultfloat << std::noshowpos
       << variant_name << ','
       << init_to_string(cfg.init) << ','
       << cfg.n << ','
       << cfg.d << ','
       << cfg.k << ','
       << cfg.threads << ','
       << sched_name << ','
       << cfg.chunk << ','
       << cfg.seed << ','
       << run << ','
       << r.iters << ','
       << std::setprecision(17) << r.inertia << ','
       << std::setprecision(12)
       << r.t_init << ','
       << r.t_io << ','
       << r.t_assign << ','
       << r.t_update << ','
       << r.t_compute << ','
       << r.t_total << '\n';
}
