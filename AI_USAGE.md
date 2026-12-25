# AI_USAGE – Công khai việc sử dụng AI

Nhóm 37 – Chủ đề 6: K-means song song (OpenMP).
Mỗi thành viên tự ghi các lần mình dùng AI theo mẫu của đề (mục B.2).
AI không được dùng để tạo số liệu, biểu đồ, log thực nghiệm hay trích dẫn. Mọi số liệu trong báo cáo và slide lấy từ `results/`.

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
- **Commit/issue liên quan:** `[TODO: hash commit "feat(omp): kmeans_omp voi 4 variant…"]`, Pull Request nhánh `b/kmeans-omp`.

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
- **Commit/issue liên quan:** `[TODO: hash commit "test(dot): thêm test_dot…"]`.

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
- **Commit/issue liên quan:** `[TODO: hash commit "fix(omp): kiểm tra đầu vào…"]`.

<!-- ===================== Hiệp ===================== -->

### 6
- **Thời gian:** [TODO]
- **Người sử dụng:** Hiệp
- **Công cụ/mô hình:** [TODO]
- **Mục đích:** [TODO]
- **Prompt hoặc tóm tắt prompt:** [TODO]
- **Kết quả:** [TODO]
- **Phần đã sử dụng:** [TODO]
- **Chỉnh sửa của nhóm:** [TODO]
- **Kiểm chứng:** [TODO]
- **Commit/issue liên quan:** [TODO]

<!-- ===================== Hậu ===================== -->

### 7
- **Thời gian:** [TODO]
- **Người sử dụng:** Hậu
- **Công cụ/mô hình:** [TODO]
- **Mục đích:** [TODO]
- **Prompt hoặc tóm tắt prompt:** [TODO]
- **Kết quả:** [TODO]
- **Phần đã sử dụng:** [TODO]
- **Chỉnh sửa của nhóm:** [TODO]
- **Kiểm chứng:** [TODO]
- **Commit/issue liên quan:** [TODO]

## Tuyên bố

Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
Mỗi thành viên hiểu và bảo vệ được các dòng mã mình phụ trách, kể cả phần có AI hỗ trợ.
Nhóm không đưa dữ liệu cá nhân ngoài họ tên và MSSV của thành viên, không đưa khóa truy cập hay đề chưa công bố lên dịch vụ AI.
Mã nguồn gửi cho AI là mã của chính dự án nhóm.
