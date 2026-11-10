K-means song song (OpenMP)

Đồ án môn Lập trình tính toán song song – Chủ đề 6: K-means song song.

Các mục đánh dấu TODO là chỗ nhóm cần điền khi làm xong. Số liệu trong báo cáo chỉ lấy từ results/raw.csv do script sinh ra, không nhập tay.

1. Thành viên
Thành viên	GitHub	Vai trò chính
A – TODO tên	@TODO	Bản tuần tự, khởi tạo (random, k-means++), sinh dữ liệu, test đối chiếu
B – TODO tên	@TODO	Bản song song OpenMP (3 variant), kiểm tra race condition, tối ưu
C – TODO tên	@TODO	CLI, timer, script benchmark, biểu đồ, bài chung (dot product), báo cáo

Đóng góp chi tiết: xem CONTRIBUTIONS.md. Việc sử dụng AI: xem AI_USAGE.md.

2. Mục tiêu
Bài chung: tính tích vô hướng của 2 vector, có bản tuần tự và bản song song.
Bài riêng (Chủ đề 6): cài đặt K-means, song song hóa bước gán cụm và bước cập nhật tâm, xử lý tranh chấp khi cộng dồn.
Khảo sát ảnh hưởng của: số điểm N, số chiều d, số cụm k, cách khởi tạo, số thread.
Báo cáo cả thời gian (speedup, efficiency) và chất lượng hội tụ (số vòng lặp, inertia).
3. Thuật toán và thiết kế PCAM

K-means lặp hai bước cho tới khi hội tụ:

Gán cụm: mỗi điểm được gán cho tâm gần nhất.
Cập nhật tâm: mỗi tâm bằng trung bình các điểm thuộc cụm.

Độ phức tạp mỗi vòng: O(N · k · d).

Bước PCAM	Áp dụng
Partition	Chia theo điểm dữ liệu: mỗi điểm là một tác vụ ở bước gán cụm
Communication	Cộng dồn tổng tọa độ và số điểm theo cụm (chỗ có thể tranh chấp)
Agglomeration	Gộp các điểm thành khối liên tiếp cho mỗi thread
Mapping	schedule(static) hoặc dynamic của OpenMP, ánh xạ khối vào thread/core
Các variant xử lý tranh chấp ở bước cập nhật tâm
Variant	Mô tả
seq	Bản tuần tự, dùng làm chuẩn đối chiếu
atomic	#pragma omp atomic trên từng phép cộng dồn
critical	Bọc đoạn cộng dồn trong critical (dùng làm mốc chậm)
local	Mỗi thread có accumulator cục bộ (có padding chống false sharing), sau đó gộp (reduction)

Quy ước chung để so sánh công bằng:

Mọi variant dùng cùng tâm khởi tạo (cùng seed).
Cùng tiêu chí dừng (tol, max_iter) và cùng cách xử lý cụm rỗng.
Khi đo thời gian có thể cố định số vòng lặp.
4. Cấu trúc thư mục
kmeans-parallel/
├── include/
│   ├── kmeans.hpp        # Interface chung: Config, Result, hàm kmeans_seq / kmeans_omp
│   ├── timer.hpp         # Timer (bọc omp_get_wtime)
│   └── io.hpp            # Đọc/ghi dữ liệu, in dòng CSV
├── src/
│   ├── main.cpp          # CLI, nạp/sinh dữ liệu, chạy và in kết quả
│   ├── data_gen.cpp      # Sinh dữ liệu Gaussian blobs (seed cố định)
│   ├── init.cpp          # Khởi tạo tâm: random, k-means++
│   ├── kmeans_seq.cpp    # Bản tuần tự
│   ├── kmeans_omp.cpp    # Bản song song OpenMP (atomic / critical / local)
│   └── dot_product.cpp   # Bài chung: tích vô hướng
├── tests/                # Test tính đúng đắn
├── scripts/
│   ├── env_info.sh       # Ghi thông tin môi trường vào results/env.txt
│   ├── run_bench.sh      # Chạy thí nghiệm, ghi results/raw.csv
│   └── plot.py           # Tính median/IQR, speedup, efficiency và vẽ biểu đồ
├── data/                 # Chỉ dữ liệu mẫu nhỏ
├── results/              # raw.csv, env.txt, figures/
├── CMakeLists.txt
├── README.md
├── AI_USAGE.md
└── CONTRIBUTIONS.md
5. Yêu cầu môi trường
Compiler hỗ trợ C++17 và OpenMP (GCC ≥ 9 hoặc Clang có libomp)
CMake ≥ 3.16
Python 3.9+ với numpy, pandas, matplotlib, scikit-learn (cho scripts/ và kiểm thử đối chiếu)
bash
pip install numpy pandas matplotlib scikit-learn

Môi trường thực nghiệm của nhóm (điền sau khi chạy scripts/env_info.sh):

Mục	Giá trị
CPU / số lõi / số thread phần cứng	TODO
RAM	TODO
Hệ điều hành	TODO
Compiler + phiên bản	TODO
Cờ tối ưu	-O3 -fopenmp
Phiên bản thư viện (CMake, Python, scikit-learn...)	TODO
6. Build
bash
git clone git@github.com:<TODO-tai-khoan>/kmeans-parallel.git
cd kmeans-parallel

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

Sau khi build, thư mục build/ có các file thực thi: kmeans, dot_bench và các test.

7. Chạy chương trình
K-means
bash
./build/kmeans --n 1000000 --d 8 --k 16 \
               --init kpp --variant local --threads 4 \
               --seed 42 --max-iter 100 --tol 1e-4 --runs 5
Tham số	Ý nghĩa	Giá trị
--n	Số điểm	số nguyên dương
--d	Số chiều	số nguyên dương
--k	Số cụm	số nguyên dương
--init	Cách khởi tạo tâm	random, kpp
--variant	Phiên bản thuật toán	seq, atomic, critical, local
--threads	Số thread	số nguyên dương
--seed	Seed (dữ liệu và khởi tạo)	số nguyên
--max-iter, --tol	Điều kiện dừng	
--runs	Số lần chạy lặp lại	mặc định 5

Mỗi lần chạy in một dòng CSV:

variant,n,d,k,threads,init,run_id,t_init,t_io,t_compute,t_total,iters,inertia
Bài chung: tích vô hướng
bash
./build/dot_bench --n 100000000 --threads 8 --runs 5
8. Kiểm thử
bash
ctest --test-dir build --output-on-failure      # test C++
python tests/compare_sklearn.py                 # đối chiếu với scikit-learn
Test	Kiểm tra
test_seq	Dataset nhỏ có đáp án biết trước
test_omp_vs_seq	Cùng seed: labels giống hệt, centroids lệch nhỏ (dung sai ~1e-9), thử 1/2/4/8 thread
test_dot	Dot product tuần tự và song song khớp trong dung sai
compare_sklearn.py	Cùng tâm khởi tạo, so sánh inertia với scikit-learn

Kiểm tra race condition: ngoài so sánh kết quả với bản tuần tự, nên chạy thêm bằng ThreadSanitizer (-fsanitize=thread) trên dữ liệu nhỏ.

9. Chạy thí nghiệm và tái lập kết quả
bash
bash scripts/env_info.sh          # ghi thông tin máy vào results/env.txt
bash scripts/run_bench.sh         # chạy toàn bộ cấu hình, ghi results/raw.csv
python scripts/plot.py            # vẽ biểu đồ vào results/figures/

Thiết kế thí nghiệm:

Kích thước dữ liệu: tối thiểu 3 mức, trong đó có một mức đủ lớn (ví dụ N = 1e5, 1e6, 1e7).
Biến khảo sát: N, d, k, cách khởi tạo, số thread (1, 2, 4, 8, ...), variant.
Mỗi cấu hình chạy ≥ 5 lần, báo cáo median cùng min–max hoặc IQR.
Chỉ số:
Speedup = T_seq / T_p
Efficiency = Speedup / p
Số vòng lặp hội tụ và inertia cuối
Cố định môi trường: OMP_NUM_THREADS, OMP_PROC_BIND=close, OMP_PLACES=cores; có lần chạy warm-up bỏ ra ngoài.
Dữ liệu lớn không commit, được sinh bằng data_gen từ seed.
10. Quy trình làm việc với Git
Nhánh
main: luôn build được, không push thẳng, chỉ merge qua Pull Request.
Mỗi việc một nhánh riêng, sống ngắn: feature/kmeans-seq, feature/omp-atomic, feature/cli-timer, feature/bench-scripts, fix/empty-cluster.
Quy trình hằng ngày
bash
git checkout main && git pull
git checkout -b feature/ten-viec

# ... code, rồi commit nhỏ ...
git add <file>
git commit -m "feat(omp): add atomic variant for centroid update"

git push -u origin feature/ten-viec
# Mở Pull Request trên GitHub
Pull Request và review chéo
Mỗi PR cần ít nhất 1 người review theo vòng: A review B, B review C, C review A.
Người review phải đọc hiểu code, chạy thử và test trước khi Approve.
Merge bằng Squash and merge hoặc Merge, sau đó xóa nhánh.
Quy ước commit message

Dạng loại(phạm vi): mô tả ngắn:

Loại	Dùng cho
feat	Tính năng mới
fix	Sửa lỗi
test	Thêm hoặc sửa test
bench	Script thí nghiệm, đo đạc
docs	Tài liệu, README, báo cáo
refactor	Sắp xếp lại code, không đổi hành vi
chore	Cấu hình, build, .gitignore
Nguyên tắc
Mỗi người dùng tài khoản GitHub riêng, tự commit phần của mình.
Commit nhỏ, đều đặn qua các tuần, không dồn vào cuối.
File dùng chung (kmeans.hpp, CMakeLists.txt): báo nhóm trước khi sửa.
Không commit dữ liệu lớn, khóa truy cập hay mật khẩu.
Mã hoặc thư viện ngoài: ghi nguồn và giấy phép (xem mục 13).
11. Phân công và lịch làm việc (5 tuần)
Tuần	Mục tiêu	Chủ yếu
1	Tạo repo, chốt kmeans.hpp, dot product, sinh dữ liệu, khung README	A, C
2	K-means tuần tự (random, k-means++), test, đối chiếu scikit-learn	A, B
3	Bản OpenMP (assign, update, 3 variant), kiểm tra race condition	B, A
4	Chạy benchmark, xuất CSV, vẽ biểu đồ, bắt đầu viết báo cáo	C, cả nhóm
5	Hoàn thiện báo cáo, slide, README, AI_USAGE.md, CONTRIBUTIONS.md; chạy lại từ đầu để kiểm tra tái lập	Cả nhóm

Tiến độ chi tiết theo dõi bằng GitHub Issues / Projects của repo.

Danh sách việc cần làm (cập nhật dần)
 Tạo repo, mời thành viên và giảng viên
 Chốt kmeans.hpp và CMakeLists.txt
 Dot product tuần tự và OpenMP
 Sinh dữ liệu Gaussian blobs
 K-means tuần tự và khởi tạo (random, k-means++)
 Test và đối chiếu scikit-learn
 OpenMP: variant atomic, critical, local
 Kiểm tra race condition (so kết quả, ThreadSanitizer)
 run_bench.sh, env_info.sh, plot.py
 Chạy thí nghiệm đầy đủ (≥ 3 kích thước, ≥ 5 lần mỗi cấu hình)
 Báo cáo (PDF/Word) và slide
 AI_USAGE.md, CONTRIBUTIONS.md
12. Kết quả chính

TODO: tóm tắt sau khi có số liệu thật (speedup tốt nhất, variant nhanh nhất, nhận xét về hội tụ). Bảng và biểu đồ lấy từ results/figures/.

13. Nguồn tham khảo và giấy phép
Thư viện / mã ngoài	Nguồn	Giấy phép	Dùng ở đâu
TODO	TODO	TODO	TODO

Tài liệu tham khảo: TODO (giáo trình, bài báo về K-means / k-means++, tài liệu OpenMP).

14. Sử dụng AI có trách nhiệm
Mọi việc dùng AI đều ghi trong AI_USAGE.md: công cụ, ngày, mục đích, prompt chính, phần được dùng hoặc chỉnh sửa, cách kiểm chứng.
Mã do AI gợi ý phải được kiểm thử, đo đạc và rà soát race condition, deadlock, sai số, rò rỉ tài nguyên.
Mỗi thành viên phải hiểu và bảo vệ được mọi dòng mã.
Không dùng AI để tạo số liệu, biểu đồ hay log thực nghiệm.
Không đưa dữ liệu cá nhân, khóa truy cập hay mã riêng tư lên dịch vụ AI công cộng.
15. Giấy phép

TODO: chọn giấy phép cho mã nguồn của nhóm (ví dụ MIT) hoặc ghi "dùng cho mục đích học tập".
