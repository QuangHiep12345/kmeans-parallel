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

### 8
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

### 9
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

### 10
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

### 11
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

### 12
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

### 13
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

### 14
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

### 15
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

### 16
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
