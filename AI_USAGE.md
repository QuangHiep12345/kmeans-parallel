# AI_USAGE – Công khai việc sử dụng AI

Nhóm 37 – Chủ đề 6: K-means song song (OpenMP) và bài chung tính tích vô hướng hai vector.
Mỗi thành viên tự ghi các lần dùng AI chính theo mẫu của đề (mục B.2).
AI không được dùng để tạo số liệu, biểu đồ, log thực nghiệm hay trích dẫn giả. Mọi số liệu và biểu đồ trong báo cáo và slide đều xuất phát từ dữ liệu thực nghiệm lưu trong `results/`.

## Lịch sử

<!-- ===================== Nam ===================== -->

### 1
- **Thời gian:** 2026-12-04 – 2026-12-05
- **Người sử dụng:** Nam
- **Công cụ/mô hình:** Claude (claude.ai), mô hình Claude Opus 5.5
- **Mục đích:** lập các bước thực hiện phần việc của Nam theo kế hoạch 3 tuần của nhóm.
- **Prompt hoặc tóm tắt prompt:** nhờ lập các bước thực hiện phần việc được giao cho Nam trong kế hoạch 3 tuần của nhóm (AI đọc file kế hoạch).
- **Kết quả:** danh sách bước theo từng tuần: khung OMP, 4 biến thể, kiểm thử, `test_dot.cpp`, `compare_sklearn.py`, các mục báo cáo.
- **Phần đã sử dụng:** dùng làm danh sách việc cần làm. Không có mã hay văn bản nào được đưa vào sản phẩm.
- **Chỉnh sửa của nhóm:** thứ tự công việc điều chỉnh theo tiến độ thực tế của Hiệp và Hậu.
- **Kiểm chứng:** đối chiếu với kế hoạch 3 tuần và yêu cầu của đề.
- **Commit/issue liên quan:** không có.

### 2
- **Thời gian:** 2026-12-05
- **Người sử dụng:** Nam
- **Công cụ/mô hình:** Claude (claude.ai), mô hình Claude Opus 5.5
- **Mục đích:** cài đặt `src/kmeans_omp.cpp` theo giao diện chung `include/kmeans.hpp`.
- **Prompt hoặc tóm tắt prompt:** gửi `kmeans.hpp` của nhóm, nhờ viết `kmeans_omp.cpp` hoàn chỉnh khớp giao diện, gồm 4 biến thể đồng bộ.
- **Kết quả:** file `kmeans_omp.cpp` gồm:
  - bước gán cụm `parallel for` với `schedule(runtime)` và `omp_set_schedule`;
  - 4 cách cộng dồn tâm: `ATOMIC`, `CRITICAL`, `LOCAL_REDUCE` (bảng riêng mỗi luồng, đệm 64 byte chống false sharing, cờ `-DKMEANS_NO_PAD`), `NO_SYNC` (cố ý sai);
  - một file test tạm `test_omp_quick.cpp` để tự kiểm tra.
- **Phần đã sử dụng:** toàn bộ `kmeans_omp.cpp`.
- **Chỉnh sửa của nhóm:**
  - Theo yêu cầu của Nam, AI tạo thêm một bản bỏ chú thích (logic không đổi); bản này được commit.
  - Nam tự tích hợp vào CMake của Hiệp, build bằng MinGW-w64 g++ 16.2, commit và tạo Pull Request.
- **Kiểm chứng:**
  - *Đúng đắn:* `test_omp_vs_seq` (Hiệp viết) so với `kmeans_seq.cpp` thật: **661/661 đạt** ở 1/2/4/8 luồng, static/dynamic. Trước khi có code của Hiệp, AI so với một bản tuần tự tạm: 96/96 đạt.
  - *Race condition:* ba biến thể có đồng bộ cho nhãn trùng hoàn toàn với bản tuần tự ở mọi số luồng. `NO_SYNC` sai 40/40 lượt, đúng như kỳ vọng. Không chạy được ThreadSanitizer vì Windows/MinGW không hỗ trợ, nên kiểm chứng bằng cách so kết quả nhiều lần chạy.
  - *Deadlock:* chỉ có một vùng `critical` có tên, không lồng khóa; mọi barrier (ngầm sau `omp for`/`single`) đều được tất cả luồng đi qua, không nằm trong nhánh điều kiện.
  - *Sai số:* tâm lệch so với bản tuần tự khoảng 10⁻¹³, do thứ tự cộng số thực khác nhau; dưới ngưỡng 10⁻⁹ của test.
  - *Rò rỉ tài nguyên:* chỉ dùng `std::vector` (RAII), không có `new`/`delete` hay `malloc` thủ công.
- **Commit/issue liên quan:** commit `"feat(omp): kmeans_omp voi 4 variant ATOMIC/CRITICAL/LOCAL_REDUCE/NO_SYNC"` (thêm `src/kmeans_omp.cpp`) trên nhánh `b/kmeans-omp`, merge vào `main`.

### 3
- **Thời gian:** 2026-12-05 – 2026-12-08
- **Người sử dụng:** Nam
- **Công cụ/mô hình:** Claude (claude.ai), mô hình Claude Opus 5.5
- **Mục đích:** giải thích lỗi và hướng dẫn cài môi trường trên Windows.
- **Prompt hoặc tóm tắt prompt:** gửi ảnh chụp lỗi PowerShell/CMake/git, hỏi cách sửa.
- **Kết quả:** hướng dẫn cài Git, GitHub CLI, CMake, MinGW-w64; sửa lỗi CMake chọn nhầm GCC 6.3 không có OpenMP; quy trình nhánh, commit, merge, push.
- **Phần đã sử dụng:** các lệnh cài đặt và lệnh git. Không có mã nào được đưa vào repo.
- **Chỉnh sửa của nhóm:** không có.
- **Kiểm chứng:** Nam tự chạy trên máy; CMake nhận GNU 16.2.0 và OpenMP 5.2, build thành công.
- **Commit/issue liên quan:** không có.

### 4
- **Thời gian:** 2026-12-08
- **Người sử dụng:** Nam
- **Công cụ/mô hình:** Claude (claude.ai), mô hình Claude Opus 5.5
- **Mục đích:** gợi ý và viết test cho bài chung (tích vô hướng, code của Hậu).
- **Prompt hoặc tóm tắt prompt:** gửi `include/dot_product.hpp`, nhờ viết `tests/test_dot.cpp`.
- **Kết quả:** test so sánh `dot_reduction`, `dot_atomic` với `dot_seq` trên dữ liệu ngẫu nhiên (nhiều độ dài, 1/2/3/4/8 luồng), cộng với các ca có đáp án chính xác: vector rỗng, vector toàn 1, vector 0..n−1.
- **Phần đã sử dụng:** toàn bộ `test_dot.cpp`, bản bỏ chú thích.
- **Chỉnh sửa của nhóm:** bỏ phần kiểm tra "kết quả reduction ổn định giữa các lần chạy", vì OpenMP không quy định thứ tự gộp kết quả nên phần này báo sai.
- **Kiểm chứng:**
  - Chạy với code thật của Hậu: **169/169 đạt**.
  - *Sai số:* so với `dot_seq` theo ngưỡng tương đối 10⁻¹² × Σ|aᵢbᵢ|; các ca có đáp án chính xác phải bằng tuyệt đối.
  - Test không tạo luồng hay cấp phát thủ công, nên không có nguy cơ deadlock hay rò rỉ.
- **Commit/issue liên quan:** commit `"test(dot): thêm test_dot kiểm tra dot_reduction và dot_atomic so với dot_seq"` (thêm `tests/test_dot.cpp`).

### 5
- **Thời gian:** 2026-12-18
- **Người sử dụng:** Nam
- **Công cụ/mô hình:** Claude (claude.ai), mô hình Claude Opus 5.5
- **Mục đích:** sửa lỗi trong `kmeans_omp.cpp` theo nhận xét review của nhóm.
- **Prompt hoặc tóm tắt prompt:** gửi ảnh nhận xét review: cấp phát trước khi kiểm tra `n, d, k`; thiếu kiểm tra `nullptr`, `max_iter`, `tol` so với `kmeans_seq.cpp`.
- **Kết quả:** chuyển phần kiểm tra lên đầu hàm, ném `std::invalid_argument` giống `kmeans_seq.cpp`.
- **Phần đã sử dụng:** toàn bộ đoạn kiểm tra đầu vào (7 dòng và 2 `#include`).
- **Chỉnh sửa của nhóm:** không có.
- **Kiểm chứng:**
  - 7 ca đầu vào sai (`X`/`init_centroids` null, `n < 0`, `k = 0`, `max_iter = 0`, `tol` NaN hoặc vô cực) đều ném đúng lỗi; `tol = -1` vẫn chạy bình thường.
  - Chạy lại `test_omp_vs_seq`: vẫn 661/661 đạt.
  - *Rò rỉ tài nguyên:* ngoại lệ được ném trước khi cấp phát, nên không rò rỉ.
- **Commit/issue liên quan:** commit `"fix(omp): kiểm tra đầu vào trước khi cấp phát, ném invalid_argument giống kmeans_seq"` (sửa `src/kmeans_omp.cpp`).

<!-- ===================== Hiệp ===================== -->

### 6
- **Thời gian:** 2026-11-18 (commit ngày 2026-11-22)
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Claude (claude.ai)
- **Mục đích:** Tạo `.gitignore` cho dự án C++/Python để không đưa thư mục build, dữ liệu lớn và tệp tạm lên Git.
- **Prompt hoặc tóm tắt prompt:** Nhờ tạo tệp `.gitignore` cho dự án `kmeans-parallel` theo cấu trúc thư mục đã thống nhất trong cùng phiên chat.
- **Kết quả:** Tệp `.gitignore` bỏ qua thư mục `build/`, tệp biên dịch, `data/large/`, `*.bin`, `results/scratch/`, cache Python, log tạm và tệp IDE; vẫn giữ `data/sample/` và CSV kết quả chính thức.
- **Phần đã sử dụng:** Toàn bộ `.gitignore` do AI tạo.
- **Chỉnh sửa của nhóm:** Hiệp từng thử thêm các dòng bỏ qua `docs/`, `*.docx`, `*.pptx`, `*.pdf`, sau đó bỏ đi theo rà soát để không chặn tệp khai báo và hình PDF; bản commit giữ đúng các quy tắc chuẩn cho C++/Python/dữ liệu lớn.
- **Kiểm chứng:** Hiệp chạy `git status` kiểm tra trực tiếp trên repo; Git bỏ qua đúng `build/` và vẫn theo dõi `data/sample/`, `results/`.
- **Commit/issue liên quan:** *"Cập nhật .gitignore và khởi tạo cấu trúc thư mục dự án"*.

### 7
- **Thời gian:** 2026-11-18 (commit ngày 2026-11-22)
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Claude (claude.ai)
- **Mục đích:** Tạo header chung `include/kmeans.hpp` để cả ba thành viên code song song theo cùng giao diện.
- **Prompt hoặc tóm tắt prompt:** Nhờ viết tệp header `include/kmeans.hpp` theo thiết kế cấu trúc dự án đã thống nhất trong cùng phiên chat.
- **Kết quả:** Tệp `include/kmeans.hpp` gồm khối chú thích quy ước chung, ba enum (`Variant`, `Init`, `Schedule`), hai struct (`Config`, `Result`) và khai báo 5 hàm (`kmeans_seq`, `kmeans_omp`, `init_random`, `init_kpp`, `gen_blobs`).
- **Phần đã sử dụng:** Toàn bộ khai báo enum, struct và chữ ký hàm trong `include/kmeans.hpp` sau khi chỉnh sửa.
- **Chỉnh sửa của nhóm:**
  - Thêm tham số mặc định `int threads = 1` cho `init_kpp` và bỏ `#include <string>` không dùng.
  - Lược bỏ khối chú thích dài trước khi commit để header gọn gàng (chuyển các quy ước chung sang `docs/conventions.md`).
- **Kiểm chứng:** Biên dịch sạch với `g++ -std=c++17 -Wall -Wextra` (0 cảnh báo); toàn bộ các tệp `.cpp` và `ctest` của cả nhóm biên dịch và chạy khớp theo header này.
- **Commit/issue liên quan:** *"Thêm giao diện chung kmeans.hpp và io.hpp"*.

### 8
- **Thời gian:** 2026-11-18 (commit ngày 2026-11-22)
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Claude (claude.ai)
- **Mục đích:** Khai báo giao diện đọc/ghi dữ liệu và xuất kết quả CSV trong `include/io.hpp`.
- **Prompt hoặc tóm tắt prompt:** Nhờ tạo tệp header `include/io.hpp` khớp với `include/kmeans.hpp` ngay sau bước chốt giao diện chung.
- **Kết quả:** Tệp `include/io.hpp` khai báo 6 hàm (`load_bin`, `save_bin`, `load_csv`, `save_csv`, `print_csv_header`, `print_csv_row`) kèm chú thích định dạng tệp và thứ tự cột CSV.
- **Phần đã sử dụng:** Toàn bộ 6 khai báo hàm trong `include/io.hpp`.
- **Chỉnh sửa của nhóm:** Dùng `#include "kmeans.hpp"`, bổ sung cột `chunk` vào quy ước 18 cột CSV trong quá trình chốt thiết kế và rút gọn chú thích trước khi commit (đưa chi tiết quy ước vào `docs/conventions.md`).
- **Kiểm chứng:** Biên dịch sạch với `g++ -std=c++17 -Wall -Wextra` (0 cảnh báo); khớp khi cài đặt `src/io.cpp`, `src/main.cpp` và chạy kiểm thử đọc/ghi.
- **Commit/issue liên quan:** *"Thêm giao diện chung kmeans.hpp và io.hpp"*.

### 9
- **Thời gian:** 2026-12-02
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Google Antigravity (Gemini)
- **Mục đích:** Tạo `CMakeLists.txt` cho dự án C++17 + OpenMP, tích hợp `CTest` và cho phép bật/tắt target an toàn khi tệp `.cpp` chưa có đủ.
- **Prompt hoặc tóm tắt prompt:** Gửi cấu trúc dự án trong `README.md`, nhờ viết `CMakeLists.txt` yêu cầu CMake >= 3.16, C++17, `find_package(OpenMP REQUIRED)`, Release mặc định `-O3`/`/O2`, thư viện tĩnh dùng chung và các target thực thi/kiểm thử tùy chọn.
- **Kết quả:** Tệp `CMakeLists.txt` gồm target cờ dùng chung `kmeans_options`, thư viện tĩnh `kmeans_core`/`dot_core`, hàm `add_optional_executable` kiểm tra `EXISTS` và cấu hình `CTest`.
- **Phần đã sử dụng:** Toàn bộ cấu trúc cấu hình trong `CMakeLists.txt`.
- **Chỉnh sửa của nhóm:** Rút gọn các dòng tiêu đề chú thích và đối chiếu lại danh sách tệp nguồn/target với `README.md`, `include/kmeans.hpp`, `include/io.hpp`.
- **Kiểm chứng:** Rà soát cú pháp, cờ tối ưu theo compiler và phụ thuộc target; dựng Release không cảnh báo và nhật ký `ctest` ngày 2026-12-21 đạt 3/3 bộ kiểm thử (`test_seq`, `test_omp_vs_seq`, `test_dot`).
- **Commit/issue liên quan:** *"Thêm cấu hình build CMakeLists.txt cho C++17 và OpenMP"*.

### 10
- **Thời gian:** 2026-12-02 (chạy kiểm thử bổ sung ngày 2026-12-05)
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Google Antigravity (Gemini)
- **Mục đích:** Cài đặt hàm sinh cụm điểm Gaussian `gen_blobs` trong `src/data_gen.cpp` theo khai báo ở `include/kmeans.hpp`.
- **Prompt hoặc tóm tắt prompt:** Gửi chữ ký `gen_blobs`, nhờ viết `src/data_gen.cpp` bằng C++17 sạch cảnh báo (`-Wall -Wextra`, `/W4`), dùng `std::mt19937(seed)` tái lập dữ liệu, tạo `k` tâm phân tách trong `[-10, 10]^d` (hỗ trợ `d, k` tới 64), lưu row-major có ép kiểu `size_t`, xử lý an toàn `sigma == 0` và thông báo lỗi tiếng Việt.
- **Kết quả:** Tệp `src/data_gen.cpp` có kiểm tra đầu vào (`std::isfinite(sigma)`, chống tràn `size_t`), sinh `k` tâm bằng lấy mẫu loại bỏ tối đa 32 lần thử kết hợp chọn ứng viên xa nhất (ngưỡng `16 * d`) và xử lý an toàn `sigma == 0`.
- **Phần đã sử dụng:** Toàn bộ hàm `gen_blobs` trong `src/data_gen.cpp`.
- **Chỉnh sửa của nhóm:** Chuyển toàn bộ chuỗi ngoại lệ và chú thích sang tiếng Việt có dấu; đối chiếu chữ ký với `include/kmeans.hpp` và `docs/conventions.md`.
- **Kiểm chứng:**
  - *Đúng đắn:* chạy bộ kiểm thử tạm `build/tmp_test_data_gen.cpp` (2026-12-05) đạt 6/6 (`invalid_arguments`, `null_true_label`, `determinism_and_seed`, `zero_sigma`, `statistical_properties`, `edge_cases_and_bounds`); `test_omp_vs_seq` dùng trực tiếp dữ liệu do `gen_blobs` sinh.
  - *Race condition & deadlock:* hàm tuần tự hoàn toàn, không dùng đa luồng.
  - *Rò rỉ tài nguyên:* chỉ dùng `std::vector` (RAII), không cấp phát thủ công.
- **Commit/issue liên quan:** *"Thêm hàm sinh dữ liệu Gaussian blobs trong src/data_gen.cpp"*.

### 11
- **Thời gian:** 2026-12-03
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Google Antigravity (Gemini)
- **Mục đích:** Cài đặt module đọc/ghi `.bin`, `.csv` và xuất bảng kết quả benchmark trong `src/io.cpp` theo `include/io.hpp` và `docs/conventions.md`.
- **Prompt hoặc tóm tắt prompt:** Gửi `include/io.hpp`, `include/kmeans.hpp` và `docs/conventions.md`, nhờ viết `src/io.cpp` bằng C++17 sạch cảnh báo gồm `save_bin`/`load_bin` (chống tràn `size_t`, không làm hỏng dữ liệu khi lỗi), `save_csv`/`load_csv` (`setprecision(17)`, xử lý CRLF, kiểm tra chặt) và `print_csv_header`/`print_csv_row` (18 cột, khôi phục trạng thái `std::ostream` bằng RAII).
- **Kết quả:** Tệp `src/io.cpp` có hàm `compute_matrix_size`, đọc/ghi nhị phân theo khối 64 MiB đối chiếu kích thước tệp, bộ phân tích số thực chặt cho CSV và lớp RAII `OstreamStateGuard`.
- **Phần đã sử dụng:** Toàn bộ mã nguồn trong `src/io.cpp`.
- **Chỉnh sửa của nhóm:** Đối chiếu 18 cột và chữ ký hàm với `include/io.hpp` và `docs/conventions.md`; xóa tệp test tạm `tests/test_io.cpp` sau khi kiểm chứng để giữ gọn `tests/`.
- **Kiểm chứng:**
  - *Đúng đắn:* dựng `kmeans_core` qua CMake (0 cảnh báo); biên dịch cờ chặt `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Werror` (0 cảnh báo); chạy kiểm thử tạm đạt 41/41 (2026-12-03) và 5/5 (2026-12-05), gồm round-trip `.bin` bit-exact, `.csv` sai số `<= 1e-15`, ca lỗi và khôi phục stream.
  - *Race condition & rò rỉ tài nguyên:* hàm tuần tự, dùng stream chuẩn, `std::vector` và RAII guard.
- **Commit/issue liên quan:** *"Thêm module đọc/ghi dữ liệu và xuất CSV benchmark trong src/io.cpp"*.

### 12
- **Thời gian:** 2026-12-04
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Google Antigravity (Gemini)
- **Mục đích:** Cài đặt hai hàm khởi tạo tâm `init_random` và `init_kpp` trong `src/init.cpp` bảo đảm tái lập kết quả giữa 1 luồng và nhiều luồng.
- **Prompt hoặc tóm tắt prompt:** Gửi `include/kmeans.hpp` và `docs/conventions.md`, nhờ viết `src/init.cpp` bằng C++17 sạch cảnh báo (thông báo tiếng Việt): `init_random` dùng Floyd's sampling `O(k * d)` với `std::mt19937(seed)`; `init_kpp` song song hóa cập nhật `min_dist2` bằng OpenMP khi `threads > 1` với thứ tự cộng tổng cố định để khớp bit-exact, có fallback khi `total <= 0`.
- **Kết quả:** Tệp `src/init.cpp` gồm `validate_common_inputs`, `init_random` (Floyd + `std::shuffle`) và `init_kpp` chia khối cố định `kBlockSize = 4096` với `schedule(static) num_threads(threads) if (threads > 1)`, cộng tổng theo thứ tự khối cố định và xử lý biên dấu phẩy động.
- **Phần đã sử dụng:** Toàn bộ mã nguồn trong `src/init.cpp`.
- **Chỉnh sửa của nhóm:** Bổ sung các ràng buộc biên (`k > n`, `threads <= 0`, Floyd's sampling, yêu cầu bit-exact đa luồng, quy ước tiếng Việt) và xóa tệp kiểm thử tạm sau khi kiểm chứng.
- **Kiểm chứng:**
  - *Đúng đắn & tái lập:* biên dịch cờ chặt 0 cảnh báo ở cả hai chế độ có và không `-fopenmp`; chạy bộ kiểm thử tạm đạt 47/47 mỗi chế độ (2026-12-04) và 7/7 (2026-12-05); `init_kpp` khớp bit-exact giữa `threads = 1, 2, 4, 8` qua `n = 17, 4096, 4097, 20000` và ca suy biến `total == 0`.
  - *Race condition & deadlock:* mỗi luồng chỉ ghi vào phần tử/khối riêng biệt, cộng tổng theo thứ tự khối cố định, không dùng khóa lồng.
  - *Rò rỉ tài nguyên:* chỉ dùng `std::vector` và `std::unordered_set` (RAII).
- **Commit/issue liên quan:** *"Thêm hàm khởi tạo tâm random và k-means++ trong src/init.cpp"*.

### 13
- **Thời gian:** 2026-12-05
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Google Antigravity (Gemini)
- **Mục đích:** Cài đặt bản K-means tuần tự chuẩn `kmeans_seq` làm mốc đối chiếu cho bản OpenMP và `scikit-learn`.
- **Prompt hoặc tóm tắt prompt:** Gửi `include/kmeans.hpp`, `include/timer.hpp` và `docs/conventions.md`, nhờ viết `src/kmeans_seq.cpp` thuần tuần tự (không `#pragma omp`), giữ nguyên tâm khi cụm rỗng, hòa khoảng cách chọn chỉ số nhỏ hơn, hỗ trợ `tol < 0` và đo riêng `t_assign`, `t_update`.
- **Kết quả:** Tệp `src/kmeans_seq.cpp` (148 dòng) và tệp test tạm `build/tmp_test_kmeans_seq.cpp`.
- **Phần đã sử dụng:** Toàn bộ `src/kmeans_seq.cpp`.
- **Chỉnh sửa của nhóm:** Đối chiếu quy ước cụm rỗng, hòa khoảng cách, mốc đo thời gian và thông báo tiếng Việt với `docs/conventions.md`; không commit tệp test tạm trong `build/`.
- **Kiểm chứng:**
  - *Đúng đắn:* dựng qua CMake không cảnh báo; `build/tmp_test_kmeans_seq.cpp` đạt PASS (gồm blobs `n=10000, d=16, k=16`, `iters=17`, `inertia=183501`). Sau đó đạt 4/4 trong `test_seq`, 661/661 trong `test_omp_vs_seq` và 52/52 khi đối chiếu `scikit-learn`.
  - *Race condition & deadlock:* thuật toán tuần tự hoàn toàn, không dùng đa luồng.
  - *Rò rỉ tài nguyên:* chỉ dùng `std::vector` (RAII), không dùng `new`/`delete`.
- **Commit/issue liên quan:** *"Thêm cài đặt K-means tuần tự trong src/kmeans_seq.cpp"*.

### 14
- **Thời gian:** 2026-12-09
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** Google Antigravity (Gemini)
- **Mục đích:** Viết bộ kiểm thử tự động đối chiếu `src/kmeans_omp.cpp` (code của Nam) với `src/kmeans_seq.cpp` và chứng minh race condition ở `NO_SYNC`.
- **Prompt hoặc tóm tắt prompt:** Gửi `include/kmeans.hpp`, `src/kmeans_omp.cpp`, `src/kmeans_seq.cpp` và `docs/conventions.md`, nhờ viết `tests/test_omp_vs_seq.cpp` kiểm tra 3 nhóm: đối chiếu `ATOMIC`/`CRITICAL`/`LOCAL_REDUCE` ở 1/2/4/8 luồng (`STATIC`/`DYNAMIC`, `chunk` 0 và 64), kiểm tra ca biên (cụm rỗng, hòa khoảng cách, bất biến đầu vào) và chạy lặp `NO_SYNC` 20 lần/mức tại 4 và 8 luồng.
- **Kết quả:** Tệp `tests/test_omp_vs_seq.cpp` gồm 661 lượt kiểm tra, in bảng thống kê sai lệch `NO_SYNC` và tương thích `CTest`; đồng thời phát hiện `kmeans_omp.cpp` thiếu kiểm tra đầu vào (chuyển Nam sửa ở mục 5).
- **Phần đã sử dụng:** Toàn bộ `tests/test_omp_vs_seq.cpp`.
- **Chỉnh sửa của nhóm:** Bỏ hàm phụ `nearly_equal` không dùng để biên dịch sạch 0 cảnh báo.
- **Kiểm chứng:**
  - *Đúng đắn:* biên dịch cờ chặt không cảnh báo; `ctest` đạt 3/3; chạy trực tiếp đạt 661/661 (Nhóm 1: 582/582, Nhóm 2: 78/78, Nhóm 3: `NO_SYNC` sai 20/20 lượt ở 4 luồng và 20/20 lượt ở 8 luồng).
  - *Rò rỉ tài nguyên:* chỉ dùng `std::vector`, không cấp phát thủ công.
- **Commit/issue liên quan:** *"test(omp): them test_omp_vs_seq doi chieu kmeans_omp va chung minh race condition"*.

### 15
- **Thời gian:** 2026-12-21 (14:34–14:36, UTC+7)
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** OpenAI Codex
- **Mục đích:** Tự động hóa đợt đo bổ sung trên máy B (kiểm thử toàn bộ, tích vô hướng ở 3 kích thước và hội tụ K-means khi bật dừng sớm).
- **Prompt hoặc tóm tắt prompt:** Nhờ rà soát các số liệu còn thiếu; khi thấy thiếu phần đo hội tụ K-means và tích vô hướng, nhờ viết script Python gọi các chương trình đã biên dịch để đo trên máy của Hiệp.
- **Kết quả:** Tệp `results/report_20261221/measure.py` tự chạy `ctest`, `test_plot.py`, `compare_sklearn.py`, gọi `kmeans.exe` và `dot_bench.exe` (1 lượt warm-up + 5 lượt đo mỗi cấu hình), ghi lệnh và thời gian tiến trình rồi gọi `scripts/plot.py`.
- **Phần đã sử dụng:** Toàn bộ `results/report_20261221/measure.py` và dữ liệu đo thật trong `results/report_20261221/data/`.
- **Chỉnh sửa của nhóm:** Hiệp kiểm tra nhật ký, tách dữ liệu warm-up và đẩy toàn bộ script, CSV gốc, nhật ký lệnh cùng mã băm SHA-256 lên GitHub.
- **Kiểm chứng:**
  - Đối chiếu [commands.txt](results/report_20261221/data/commands.txt) với [env.txt](results/report_20261221/data/env.txt) (kèm SHA-256 của `kmeans.exe` và `dot_bench.exe`).
  - Đủ 5 lượt chính thức mỗi cấu hình: 20 dòng [convergence/raw_kmeans.csv](results/report_20261221/data/convergence/raw_kmeans.csv), 135 dòng [dot/raw_dot.csv](results/report_20261221/data/dot/raw_dot.csv) và 60 dòng [dot/dot_total.csv](results/report_20261221/data/dot/dot_total.csv).
- **Commit/issue liên quan:** *"Thêm kết quả thực nghiệm tích vô hướng và hội tụ K-means"*.

<!-- ===================== Hậu ===================== -->

### 16
- **Thời gian:** 2026-12-05.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Tạo đồng hồ đo hiệu năng.
- **Prompt hoặc tóm tắt prompt:** Viết Timer header-only dùng omp_get_wtime(), có start()/elapsed() trả giây; quy định hành vi trước start(), không I/O; kiểm tra sleep 100 ms.
- **Kết quả:** Header Timer và bài kiểm tra.
- **Phần đã sử dụng:** `include/timer.hpp`.
- **Chỉnh sửa của nhóm:** elapsed() trước start() trả 0; start() đặt lại mốc; dùng trên cùng thread.
- **Kiểm chứng:** Biên dịch và chạy kiểm tra MinGW/OpenMP thành công.
- **Commit/issue liên quan:** Thêm bộ đo thời gian OpenMP.

### 17
- **Thời gian:** 2026-12-05.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Cài ba phiên bản tích vô hướng.
- **Prompt hoặc tóm tắt prompt:** Viết dot_seq, dot_reduction, dot_atomic nhận vector; kiểm tra kích thước, vector rỗng trả 0; chỉ số ptrdiff_t; reduction static, atomic mỗi vòng; không đo thời gian/I/O.
- **Kết quả:** Giao diện và triển khai ba hàm.
- **Phần đã sử dụng:** `include/dot_product.hpp`, `src/dot_product.cpp`.
- **Chỉnh sửa của nhóm:** Kiểm tra threads > 0; giữ atomic mỗi phần tử.
- **Kiểm chứng:** Build C++17/OpenMP thành công; đối chiếu bằng test_dot (mục 4).
- **Commit/issue liên quan:** Thêm tích vô hướng tuần tự, reduction và atomic.

### 18
- **Thời gian:** 2026-12-05.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Viết CLI benchmark tích vô hướng.
- **Prompt hoặc tóm tắt prompt:** Viết dot_bench với --size, --threads, --run-id, --seed, --out; sinh bằng mt19937_64; khởi tạo ngoài đo, warm-up riêng; đo ba variant, ghi CSV và cảnh báo rel_error >1e-9.
- **Kết quả:** CLI sinh dữ liệu, đo và ghi CSV.
- **Phần đã sử dụng:** `src/dot_bench.cpp`.
- **Chỉnh sửa của nhóm:** Khởi tạo tuần tự để dữ liệu không phụ thuộc số thread; seq ghi threads=1, result 17 chữ số.
- **Kiểm chứng:** Chạy thử đúng 3 dòng/7 cột, sai số <1e-9; size=0 trả mã 1, lỗi mở file trả mã 2.
- **Commit/issue liên quan:** Thêm chương trình benchmark tích vô hướng.

### 19
- **Thời gian:** 2026-12-05.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Ghi môi trường Windows.
- **Prompt hoặc tóm tắt prompt:** Viết env_info.ps1 tương thích PowerShell 5.1: CIM, thông tin máy/công cụ, OMP_*, Git; UTF-8, đường dẫn Unicode; không ghi người dùng/IP, thiếu dữ liệu ghi không xác định.
- **Kết quả:** Script metadata Windows.
- **Phần đã sử dụng:** Bản PowerShell ban đầu, sau thay bằng Bash.
- **Chỉnh sửa của nhóm:** Sửa lỗi encoding PowerShell 5.1; chỉ định UTF-8 bằng .NET.
- **Kiểm chứng:** Chạy từ ngoài repo; kiểm tra CIM, UTF-8 và không lộ người dùng/IP.
- **Commit/issue liên quan:** Thêm script môi trường Windows, sau chuyển sang Bash.

### 20
- **Thời gian:** 2026-12-13.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Ghi môi trường bằng MSYS2 Bash.
- **Prompt hoặc tóm tắt prompt:** Viết env_info.sh chạy từ mọi thư mục, ghi thông tin máy/công cụ, OMP_* và Git; quote đường dẫn, không ghi người dùng/IP, không ghi đè metadata cũ.
- **Kết quả:** Script Bash xuất metadata UTF-8.
- **Phần đã sử dụng:** `scripts/env_info.sh`.
- **Chỉnh sửa của nhóm:** Thêm --out theo batch, dùng PYTHON đã chọn và ghi phiên bản thư viện.
- **Kiểm chứng:** Syntax đạt; chạy được với đường dẫn Unicode; file đã có trả mã 2, hash không đổi.
- **Commit/issue liên quan:** Thêm và hoàn thiện script môi trường Bash.

### 21
- **Thời gian:** 2026-12-08.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Điều phối CLI K-means.
- **Prompt hoặc tóm tắt prompt:** Viết main.cpp đọc CLI, kiểm tra tham số, sinh dữ liệu/tâm qua hàm chung, gọi một lần K-means và ghi CSV; main đo t_io/t_init/t_total; tol âm hợp lệ, nosync chỉ chẩn đoán; stub riêng không ghi số liệu thật.
- **Kết quả:** CLI và stub kiểm tra tạm thời.
- **Phần đã sử dụng:** `src/main.cpp`; stub được bỏ khi tích hợp bản thật.
- **Chỉnh sửa của nhóm:** Xử lý Unicode; seq dùng 1 thread, static/chunk=0; ánh xạ schedule/chunk sang Config.
- **Kiểm chứng:** Stub không ghi CSV; k>n hoặc seq nhiều thread báo lỗi; Quick chạy được sau tích hợp.
- **Commit/issue liên quan:** Thêm CLI, bỏ stub và chuẩn hóa tham số bản tuần tự.

### 22
- **Thời gian:** 2026-12-13.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Kiểm thử K-means tuần tự.
- **Prompt hoặc tóm tắt prompt:** Viết test_seq với tâm cố định và bốn ca tính tay: 1D, cụm rỗng, cách đều, 2D; CHECK thay assert, sai số 1e-12; in đạt/trượt và trả mã lỗi.
- **Kết quả:** Bốn ca kiểm tra nhãn, tâm và inertia.
- **Phần đã sử dụng:** `tests/test_seq.cpp`.
- **Chỉnh sửa của nhóm:** Kiểm tra cả một vòng và tới hội tụ; giữ nguyên đáp án tính tay.
- **Kiểm chứng:** Build -O3 -DNDEBUG; cả bốn ca đạt.
- **Commit/issue liên quan:** Thêm kiểm thử bản tuần tự.

### 23
- **Thời gian:** 2026-12-13.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Tổng hợp và vẽ kết quả benchmark.
- **Prompt hoặc tóm tắt prompt:** Viết plot.py dùng pandas/matplotlib Agg, input/output-dir; kiểm tra schema và dữ liệu; tính median/min-max/IQR, speedup/efficiency với baseline đúng; vẽ PNG 200 dpi/PDF, kèm CSV giả và phụ thuộc trong README.
- **Kết quả:** Script tổng hợp, biểu đồ và dữ liệu kiểm tra công thức.
- **Phần đã sử dụng:** `scripts/plot.py`, `data/sample/fake_benchmark/`.
- **Chỉnh sửa của nhóm:** Gom một baseline dot; thêm cảnh báo phân tán, thời gian ngắn, sai số dot; kiểm tra staging/raw mà không ghi đè.
- **Kiểm chứng:** CSV giả cho S=2, E=1; chấp nhận result âm; 3 test_plot đạt, kiểm tra ảnh và hash dữ liệu không đổi.
- **Commit/issue liên quan:** Thêm plot, kiểm tra chất lượng và bài kiểm thử.

### 24
- **Thời gian:** 2026-12-13.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Tự động hóa benchmark.
- **Prompt hoặc tóm tắt prompt:** Viết run_bench.sh --mode quick|full, --dry-run; Release/CTest/metadata, warm-up riêng, tối thiểu 5 lần, cùng seed, một baseline seq; tách batch, báo lệnh lỗi, gọi plot.py và không sửa CSV tay.
- **Kết quả:** Pipeline build, test, đo và plot.
- **Phần đã sử dụng:** `scripts/run_bench.sh` và hướng dẫn README.
- **Chỉnh sửa của nhóm:** Dùng Ninja cho Unicode, hỗ trợ PYTHON, ghi seed/max_iter/tol và giữ staging/warm-up.
- **Kiểm chứng:** Dry-run không tạo file; Quick đủ 70 dòng K-means, 25 dòng dot, mỗi nhóm 5 lần; CTest 3/3. Chỉ kết luận pilot: [báo cáo](docs/pilot_quick_20261213_230612.md).
- **Commit/issue liên quan:** Thêm điều phối benchmark và hướng dẫn sử dụng.

### 25
- **Thời gian:** 2026-12-13.
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** OpenAI Codex.
- **Mục đích:** Đối chiếu với scikit-learn.
- **Prompt hoặc tóm tắt prompt:** Bổ sung tests/compare_sklearn.py để so K-means với thư viện ngoài bằng cùng dữ liệu và tâm đầu.
- **Kết quả:** Python đối chiếu, runner C++ và target CMake.
- **Phần đã sử dụng:** `tests/compare_sklearn.py`, `tests/sklearn_runner.cpp`.
- **Chỉnh sửa của nhóm:** Lloyd, init cố định, n_init=1; ghép chỉ số cụm; không yêu cầu số vòng giống nhau; ca cụm rỗng/cách đều dùng native test.
- **Kiểm chứng:** 52/52 đối chiếu đạt với seq/atomic/critical/local, 1/2/4/8 thread; scikit-learn 1.9.1, rtol=1e-9, atol=1e-12. Chạy riêng ngoài CTest.
- **Commit/issue liên quan:** Thêm đối chiếu scikit-learn và runner.

## Tuyên bố

Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
Mỗi thành viên hiểu và bảo vệ được các dòng mã mình phụ trách, kể cả phần có AI hỗ trợ.
Nhóm không đưa dữ liệu cá nhân ngoài họ tên và MSSV của thành viên, không đưa khóa truy cập hay đề chưa công bố lên dịch vụ AI.
Mã nguồn gửi cho AI là mã của chính dự án nhóm.
