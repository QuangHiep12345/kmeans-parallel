# K-means song song (OpenMP)

Đồ án môn **Lập trình tính toán song song** – Chủ đề 6: K-means song song.

Dự án cài đặt thuật toán phân cụm K-means bằng C++17 ở hai phiên bản: **tuần tự** và **song song hóa bằng OpenMP**. Nhóm tập trung vào bài toán xử lý tranh chấp (race condition) khi cộng dồn tọa độ để cập nhật tâm cụm, so sánh nhiều cách xử lý và đánh giá hiệu năng cùng chất lượng hội tụ. Kèm theo là bài chung của môn: **tích vô hướng của hai vector**.

## Thành viên

| Thành viên | GitHub | Vai trò chính |
|---|---|---|
| A – TODO tên | @TODO | Nền tảng và bản tuần tự: `kmeans.hpp`, `io`, sinh dữ liệu, khởi tạo tâm, K-means tuần tự, `CMakeLists.txt` |
| B – TODO tên | @TODO | Phần lõi song song: các variant OpenMP, kiểm tra race condition, đối chiếu scikit-learn |
| C – TODO tên | @TODO | Công cụ đo: CLI, timer, script benchmark, biểu đồ, bài chung (tích vô hướng) |

Đóng góp chi tiết xem `CONTRIBUTIONS.md`. Việc sử dụng AI xem `AI_USAGE.md`.

## Mục tiêu

**Bài chung.** Tính tích vô hướng của hai vector, có bản tuần tự và bản song song, so sánh thời gian.

**Bài riêng (Chủ đề 6).** Cài đặt K-means, song song hóa bước gán cụm và bước cập nhật tâm, xử lý tranh chấp khi cộng dồn. Khảo sát ảnh hưởng của:

- số điểm dữ liệu `n`,
- số chiều `d`,
- số cụm `k`,
- cách khởi tạo tâm (ngẫu nhiên hoặc k-means++),
- số thread và cách lập lịch (static, dynamic).

Báo cáo cả **thời gian** (speedup, efficiency) và **chất lượng hội tụ** (số vòng lặp, inertia).

## Thuật toán

K-means lặp hai bước cho tới khi hội tụ:

1. **Gán cụm:** mỗi điểm được gán cho tâm gần nhất.
2. **Cập nhật tâm:** mỗi tâm bằng trung bình các điểm thuộc cụm đó.

Thuật toán dừng khi tâm gần như không đổi (ngưỡng `tol`) hoặc đạt số vòng lặp tối đa (`max_iter`). Độ phức tạp mỗi vòng lặp là O(n · k · d).

Hai cách khởi tạo tâm được cài đặt:

- **Random:** chọn ngẫu nhiên k điểm dữ liệu làm tâm.
- **k-means++:** chọn tâm lần lượt theo xác suất tỉ lệ với bình phương khoảng cách tới tâm gần nhất đã chọn, thường cho khởi đầu tốt hơn và ít vòng lặp hơn.

Dữ liệu thí nghiệm được sinh tổng hợp dưới dạng các đám mây điểm Gaussian (Gaussian blobs) với seed cố định, nên cùng seed luôn cho cùng dữ liệu.

## Thiết kế song song theo PCAM

| Bước | Áp dụng trong dự án |
|---|---|
| **Partition** | Chia theo điểm dữ liệu: mỗi điểm là một tác vụ độc lập ở bước gán cụm |
| **Communication** | Cộng dồn tổng tọa độ và số điểm theo từng cụm. Đây là chỗ có thể tranh chấp giữa các thread |
| **Agglomeration** | Gộp các điểm liên tiếp thành khối cho mỗi thread để giảm chi phí lập lịch và tận dụng cache |
| **Mapping** | Dùng `schedule(static)` hoặc `schedule(dynamic)` của OpenMP để ánh xạ khối vào thread/core |

Bước gán cụm song song hóa tự nhiên vì các điểm độc lập với nhau. Khó khăn nằm ở bước cập nhật tâm, nơi nhiều thread cùng cộng vào các tổng chung.

## Các variant xử lý tranh chấp

| Variant | Ý tưởng | Vai trò |
|---|---|---|
| `seq` | Bản tuần tự | Chuẩn đúng để đối chiếu mọi bản khác |
| `atomic` | `#pragma omp atomic` trên từng phép cộng dồn | So sánh |
| `critical` | Bọc cả đoạn cộng dồn trong `critical`, mỗi lúc chỉ một thread vào | Mốc chậm |
| `local` | Mỗi thread có accumulator cục bộ (có padding chống false sharing), cuối cùng gộp lại (reduction) | Dự kiến nhanh nhất, chạy chính |
| `nosync` | Không đồng bộ gì, **cố ý sai** | Chứng minh race condition, không dùng để so tốc độ |

Quy ước để so sánh công bằng: mọi variant dùng cùng tâm khởi tạo (cùng seed), cùng tiêu chí dừng và cùng cách xử lý cụm rỗng. Khi cần đo thời gian thuần, có thể cố định số vòng lặp.

## Bài chung: tích vô hướng

Ba cách tính tích vô hướng của hai vector:

- tuần tự,
- OpenMP với `reduction`,
- OpenMP với `atomic`.

Chương trình `dot_bench` sinh hai vector, chạy ba cách, đo thời gian và ghi kết quả ra CSV.

## Thiết kế thí nghiệm

- **Kích thước dữ liệu:** tối thiểu 3 mức, trong đó có một mức đủ lớn.
- **Biến khảo sát:** `n`, `d`, `k`, cách khởi tạo, số thread, variant, kiểu lập lịch.
- **Độ lặp:** mỗi cấu hình chạy ít nhất 5 lần, báo cáo median cùng min–max hoặc IQR.
- **Chỉ số hiệu năng:** Speedup = T_seq / T_p, Efficiency = Speedup / p.
- **Chỉ số hội tụ:** số vòng lặp và inertia cuối.
- **Phân tách thời gian:** thời gian khởi tạo, I/O, bước gán, bước cập nhật, tổng tính toán và tổng cộng.
- **Môi trường:** cố định môi trường chạy, ghi lại cấu hình máy vào `results/env.txt`.

Mỗi lần chạy ghi một dòng CSV gồm cấu hình, số vòng lặp, inertia và các mốc thời gian. Mọi số liệu và biểu đồ trong báo cáo chỉ lấy từ các file CSV do script sinh ra, không nhập tay.

| Mục | Giá trị |
|---|---|
| CPU / số lõi / số thread phần cứng | TODO |
| RAM | TODO |
| Hệ điều hành | TODO |
| Compiler + phiên bản | TODO |
| Cờ tối ưu | `-O3 -fopenmp` |
| Phiên bản thư viện (CMake, Python, scikit-learn...) | TODO |

## Kiểm thử

| Test | Kiểm tra |
|---|---|
| `test_seq` | Bản tuần tự trên dataset nhỏ có đáp án biết trước, gồm ca cụm rỗng và ca hai tâm cách đều |
| `test_omp_vs_seq` | Bản song song cho cùng kết quả với bản tuần tự khi chạy 1/2/4/8 thread. Riêng `nosync` thì đếm số lần sai |
| `test_dot` | Ba cách tính tích vô hướng khớp nhau trong dung sai |
| `compare_sklearn.py` | So inertia cuối với scikit-learn khi xuất phát từ cùng tâm đầu |

Ngoài so sánh kết quả với bản tuần tự, race condition còn được rà soát bằng công cụ phân tích luồng (ThreadSanitizer hoặc Archer).

## Cấu trúc thư mục

```
kmeans-parallel/
├── include/
│   ├── kmeans.hpp          # Interface chung: Config, Result, khai báo hàm
│   ├── io.hpp              # Đọc/ghi dữ liệu, in dòng CSV
│   ├── timer.hpp           # Đồng hồ đo thời gian
│   └── dot_product.hpp     # Khai báo 3 hàm tích vô hướng
├── src/
│   ├── main.cpp            # CLI, nạp/sinh dữ liệu, chạy và ghi kết quả
│   ├── data_gen.cpp        # Sinh dữ liệu Gaussian blobs
│   ├── init.cpp            # Khởi tạo tâm: random, k-means++
│   ├── io.cpp              # Đọc/ghi nhị phân và CSV
│   ├── kmeans_seq.cpp      # Bản tuần tự
│   ├── kmeans_omp.cpp      # Bản song song OpenMP (các variant)
│   ├── dot_product.cpp     # Bài chung: tích vô hướng
│   └── dot_bench.cpp       # Chương trình đo bài chung
├── tests/                  # test_seq, test_omp_vs_seq, test_dot, compare_sklearn.py
├── scripts/
│   ├── gen_data.sh         # Sinh sẵn dữ liệu lớn cho benchmark
│   ├── env_info.sh         # Ghi thông tin môi trường
│   ├── run_bench.sh        # Chạy hàng loạt cấu hình thí nghiệm
│   └── plot.py             # Tính median, speedup, efficiency và vẽ biểu đồ
├── data/
│   └── sample/             # Dữ liệu mẫu nhỏ (dữ liệu lớn không commit)
├── results/                # CSV thô, env.txt, biểu đồ
├── docs/                   # Báo cáo và slide
├── CMakeLists.txt
├── README.md
├── AI_USAGE.md
└── CONTRIBUTIONS.md
```

Luồng chạy tổng thể: `main.cpp` đọc tham số, nạp hoặc sinh dữ liệu, khởi tạo tâm, chạy bản tuần tự hoặc song song, rồi ghi một dòng kết quả vào CSV. `plot.py` đọc CSV để tính speedup, efficiency và vẽ biểu đồ.

## Yêu cầu môi trường

- Compiler hỗ trợ C++17 và OpenMP (GCC ≥ 9, hoặc Clang có libomp)
- CMake ≥ 3.16
- Python 3.9+ với `numpy`, `pandas`, `matplotlib`, `scikit-learn` (cho script vẽ biểu đồ và kiểm thử đối chiếu)
- bash

## Nguồn tham khảo và giấy phép

| Thư viện / mã ngoài | Nguồn | Giấy phép | Dùng ở đâu |
|---|---|---|---|
| TODO | TODO | TODO | TODO |

Tài liệu tham khảo: TODO (giáo trình, bài báo về K-means và k-means++, tài liệu OpenMP).

Giấy phép mã nguồn: TODO (ví dụ MIT, hoặc ghi "dùng cho mục đích học tập").

## Sử dụng AI có trách nhiệm

Mọi việc dùng AI đều được ghi trong `AI_USAGE.md` (công cụ, ngày, mục đích, prompt chính, phần được dùng hoặc chỉnh sửa, cách kiểm chứng). Mã do AI gợi ý đều được kiểm thử và rà soát race condition, sai số, rò rỉ tài nguyên. Mỗi thành viên hiểu và bảo vệ được mọi dòng mã. AI không được dùng để tạo số liệu, biểu đồ hay log thực nghiệm.
