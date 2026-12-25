# K-means song song bằng OpenMP

**Nhóm 37 · Lập trình tính toán song song · C++17**

Nhóm thực hiện hai bài trên CPU đa nhân dùng bộ nhớ chia sẻ. Bài chung so sánh `reduction` và `atomic` khi tính tích vô hướng hai vectơ. Ở chủ đề 6, nhóm song song hóa bước gán cụm và cập nhật tâm của thuật toán Lloyd, sau đó đo chi phí đồng bộ và ảnh hưởng của cách khởi tạo đến hội tụ.

## Kết quả trong báo cáo

Mỗi cấu hình có một lượt làm nóng riêng và năm lượt đo chính thức. Bảng dưới dùng trung vị của năm lượt đo. Các liên kết dẫn đến dữ liệu đã lưu, có thể xem trực tiếp trên GitHub.

| Thí nghiệm | Kết quả tiêu biểu | Dữ liệu |
|---|---|---|
| Tích vô hướng (mục 2.4) | Với 20 triệu phần tử, bản tuần tự mất 20 ms. Ở 8 luồng, `reduction` mất 16 ms và `atomic` mất 776 ms. | [Thời gian hàm](results/report_20261221/data/dot/raw_dot.csv) · [Thời gian tiến trình](results/report_20261221/data/dot/dot_total.csv) · [Thống kê](results/report_20261221/data/dot/analysis/summary.csv) |
| Hiệu năng K-means sau 10 vòng Lloyd (mục 4.2–4.6.1) | Với 1 triệu điểm, `d = k = 16`, K-means++ và lịch tĩnh, `local` 8 luồng giảm thời gian tính từ 1,364 s xuống 0,386 s. Mức tăng tốc đạt 3,53 lần khi tính riêng vòng Lloyd và 1,89 lần khi tính tổng thời gian. | [CSV gốc](results/batch_20261219_131450_focused_1281/raw_kmeans.csv) · [Thống kê](results/batch_20261219_131450_focused_1281/analysis/summary.csv) |
| Hội tụ K-means khi bật dừng sớm (mục 4.6.2) | Với 100.000 điểm, `d = k = 16`, `local` 4 luồng và `seed = 42`, Random cần 108 vòng (0,610 s tổng cộng), K-means++ cần 48 vòng (0,312 s). | [CSV gốc](results/report_20261221/data/convergence/raw_kmeans.csv) · [Thống kê](results/report_20261221/data/convergence/analysis/summary.csv) |

Để so sánh hiệu năng, nhóm cố định 10 vòng Lloyd. Để đánh giá hội tụ, nhóm bật dừng sớm và ghi số vòng, inertia cuối cùng và tổng thời gian. Mỗi phép tính mức tăng tốc dùng mốc tuần tự trong cùng đợt đo, trên cùng phần cứng và cùng cấu hình dữ liệu.

## Thành viên

| Họ và tên | MSSV | GitHub | Công việc chính |
|---|---|---|---|
| Đinh Quang Hiệp | 20237327 | [@QuangHiep12345](https://github.com/QuangHiep12345) | Khung dự án, sinh dữ liệu, khởi tạo tâm, K-means tuần tự, kiểm thử đối chiếu OpenMP, đo thời gian tính tích vô hướng và đánh giá hội tụ K-means |
| Lại Thành Nam | 20237368 | [@namlaithanh412](https://github.com/namlaithanh412) | K-means OpenMP, xử lý tranh chấp, hạn chế chia sẻ giả, kiểm thử tích vô hướng và tổng hợp bài trình chiếu |
| Hoàng Công Hậu | 20237326 | [@conghau13](https://github.com/conghau13) | Tích vô hướng, bộ đo thời gian, điều phối thực nghiệm, kiểm thử bản tuần tự, đối chiếu scikit-learn và tổng hợp số liệu |

Cả ba thành viên cùng viết báo cáo. Hồ sơ nhóm gồm `CONTRIBUTIONS.md` (phân công và các commit tiêu biểu) và `AI_USAGE.md` (khai báo sử dụng AI).

## Tạo lại bảng thống kê và biểu đồ từ CSV

Dùng **PowerShell** tại thư mục gốc của kho. Bước này chỉ cần Python cùng các thư viện phân tích. Có thể bỏ qua phần biên dịch nếu chỉ cần kiểm tra số liệu đã công bố.

```powershell
python -m pip install numpy pandas matplotlib

$hieuNang = "results/batch_20261219_131450_focused_1281"
$tichVoHuongVaHoiTu = "results/report_20261221/data"
python scripts/plot.py --input-dir "$hieuNang" --output-dir results/scratch/hieu-nang-kmeans
python scripts/plot.py --input-dir "$tichVoHuongVaHoiTu/dot" --output-dir results/scratch/tich-vo-huong
python scripts/plot.py --input-dir "$tichVoHuongVaHoiTu/convergence" --output-dir results/scratch/hoi-tu-kmeans
```

Mỗi thư mục đầu ra có `summary.csv` và `figures/` chứa biểu đồ PNG, PDF. [Script thống kê](scripts/plot.py) tính trung vị, min, max, hai tứ phân vị và `IQR = Q3 − Q1`. Các thời gian trong CSV dùng đơn vị giây.

- **K-means.** `t_compute = t_assign + t_update`. `t_total` tính từ lúc bắt đầu cấp phát dữ liệu đến khi hoàn tất tính inertia, trước khi ghi CSV. Dữ liệu sinh trong RAM nên `t_io = 0`.
- **Tích vô hướng.** `time_s` đo riêng từng hàm. Mỗi cặp kích thước và lượt đo chỉ giữ một mốc tuần tự trong `raw_dot.csv`. Cột `process_s` trong `dot_total.csv` đo cả tiến trình chạy ba phiên bản, dùng riêng cho Bảng 2.2. Script vẽ biểu đồ không tổng hợp cột này.
- **Mức tăng tốc và hiệu suất.** `speedup = median(T_seq) / median(T_p)`, `efficiency = speedup / p` với `p` là số luồng. Script dùng `t_compute` cho K-means và `time_s` cho tích vô hướng. Để tính mức tăng tốc toàn chương trình K-means, lấy tỷ số hai giá trị `t_total_median` tương ứng.

| Phép đo | Dữ liệu chính thức | Nhật ký |
|---|---|---|
| Hiệu năng K-means với 10 vòng Lloyd | 32 cấu hình, 160 dòng | [Môi trường đo](results/batch_20261219_131450_focused_1281/env.txt) |
| Hội tụ K-means | 4 cấu hình, 20 dòng | [Môi trường đo](results/report_20261221/data/env.txt) |
| Tích vô hướng | 27 cấu hình, 135 dòng và 60 lượt đo thời gian tiến trình | [Môi trường đo](results/report_20261221/data/env.txt) |

Khi kiểm tra hạt giống và điều kiện dừng, có thể đối chiếu [các lệnh đo tích vô hướng và hội tụ K-means](results/report_20261221/data/commands.txt).

## Biên dịch và kiểm thử

Các lệnh sau dùng Windows 64-bit, GCC/MinGW-w64 hỗ trợ C++17 và OpenMP, CMake từ 3.16, Ninja và Python. Mở PowerShell tại thư mục chứa [CMakeLists.txt](CMakeLists.txt). Đảm bảo `g++`, `cmake`, `ctest`, `ninja` và `python` có trong `PATH`.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DBUILD_KMEANS_APP=ON -DBUILD_DOT_BENCH=ON
cmake --build build --parallel 2
cmake -E chdir build ctest --output-on-failure
```

CTest chạy ba chương trình C++. Khi đo lại cả đợt, nên dùng các phiên bản CMake trong bảng môi trường bên dưới vì script đo còn dùng các tùy chọn `ctest --test-dir` và `--no-tests=error`.

Chạy thêm hai bộ kiểm thử Python từ thư mục gốc. [Bộ đối chiếu](tests/compare_sklearn.py) dùng chương trình `build/sklearn_runner.exe` do CMake tạo.

```powershell
python -m pip install numpy pandas matplotlib scipy scikit-learn threadpoolctl
python tests/test_plot.py -v
python tests/compare_sklearn.py
```

| Bộ kiểm thử | Nội dung | Kết quả kiểm thử |
|---|---|---|
| [test_seq](tests/test_seq.cpp) | Nhãn, tâm và inertia trên dữ liệu nhỏ, gồm cụm rỗng và điểm cách đều hai tâm | 4/4 trường hợp đạt |
| [test_omp_vs_seq](tests/test_omp_vs_seq.cpp) | Đối chiếu OpenMP với bản tuần tự ở 1, 2, 4 và 8 luồng, kiểm tra riêng `NO_SYNC` | 661/661 kiểm tra đạt |
| [test_dot](tests/test_dot.cpp) | So sánh `reduction`, `atomic` và bản tuần tự | 169/169 kiểm tra đạt |
| [test_plot.py](tests/test_plot.py) | Công thức thống kê, cảnh báo và bảo toàn CSV gốc | 3/3 kiểm thử đạt |
| [compare_sklearn.py](tests/compare_sklearn.py) | So sánh nhãn, tâm cụm và inertia với scikit-learn từ cùng dữ liệu và tâm ban đầu | 52/52 phép đối chiếu đạt |

`NO_SYNC` cố ý cho nhiều luồng ghi vào cùng ô nhớ. Trong đợt kiểm thử đã ghi nhận, kết quả sai ở 40/40 lượt. Kiểm thử này đạt khi phát hiện sai lệch. Số lần sai có thể thay đổi giữa các lần chạy.

## Chạy thử từng chương trình

Sau khi biên dịch, có thể chạy thử K-means với 100.000 điểm và tính tích vô hướng với 5 triệu phần tử. Các lệnh PowerShell sau ghi vào một thư mục riêng để tránh nối thêm dòng vào dữ liệu gốc.

```powershell
$demo = "results/scratch/thu-$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')"
New-Item -ItemType Directory -Path $demo -Force | Out-Null
$env:OMP_DYNAMIC = "FALSE"
./build/kmeans.exe --n 100000 --d 16 --k 16 --init kpp --variant seq --threads 1 --seed 42 --max-iter 300 --tol 1e-8 --run-id 1 --out "$demo/raw_kmeans.csv"
./build/kmeans.exe --n 100000 --d 16 --k 16 --init kpp --variant local --threads 4 --seed 42 --max-iter 300 --tol 1e-8 --run-id 1 --out "$demo/raw_kmeans.csv"
./build/dot_bench.exe --size 5000000 --threads 4 --seed 42 --run-id 1 --out "$demo/raw_dot.csv"
```

Hai lệnh K-means ghi hai dòng kết quả để so sánh bản tuần tự với bản song song. Một lần gọi `dot_bench` ghi ba dòng tương ứng với `seq`, `reduction` và `atomic`. Các lệnh này chỉ chạy thử một lượt. Để tính trung vị và IQR theo báo cáo, dùng quy trình năm lượt đo dưới đây.

## Đo lại các cấu hình trong báo cáo

### Đo hiệu năng K-means với 10 vòng Lloyd

Mở **MSYS2 MinGW64 Bash** tại thư mục gốc. Ngoài các công cụ biên dịch, cần Git, `powershell.exe` và Python có NumPy, pandas, Matplotlib. Nếu cần chọn trình thông dịch khác, đặt biến `PYTHON` trỏ tới Python đã cài các thư viện này.

[Script hiện tại](scripts/run_bench.sh) hỗ trợ `quick` và `full`. Đợt 19/12 dùng chế độ `focused` trong [bản lưu của đợt đo](results/batch_20261219_131450_focused_1281/run_recipe.sh). Script tìm thư mục gốc qua thư mục cha và gọi hai tệp bên cạnh nó. Khối lệnh dưới đây tạo một thư mục tạm ngay dưới gốc kho, chuẩn hóa xuống dòng LF trên các bản sao và in kế hoạch chạy.

```bash
runner=$(mktemp -d ./build-run.XXXXXX) &&
tr -d '\r' < results/batch_20261219_131450_focused_1281/run_recipe.sh > "$runner/run_bench.sh" &&
tr -d '\r' < scripts/env_info.sh > "$runner/env_info.sh" &&
cp scripts/plot.py "$runner/plot.py" &&
bash "$runner/run_bench.sh" --mode focused --dry-run
```

Kiểm tra kế hoạch có 32 cấu hình, 160 lượt đo và 32 lượt làm nóng. Để thực hiện đợt đo, chạy lệnh sau trong cùng cửa sổ Bash.

```bash
bash "$runner/run_bench.sh" --mode focused
```

Script biên dịch vào `build-bench-ninja/`, chạy CTest và ghi một đợt mới vào `results/batch_<thời_gian>_focused_<pid>/`. Các phép đo dùng `max_iter = 10`, `tol = -1` và `chunk = 0`. Cấu hình lớn nhất có 10 triệu điểm. Nhật ký đợt đo hiệu năng ghi commit `d99e629` cùng các thay đổi chưa commit. Quy trình trên dùng cấu hình đo đã lưu với mã nguồn hiện tại.

Để thử các chế độ khác, thay `focused` bằng `quick` hoặc `full` trong lệnh xem trước. Chế độ `quick` chạy K-means với 100.000 điểm và tích vô hướng với 10 triệu phần tử. Chế độ `full` tăng lên 100 vòng Lloyd và khảo sát cả hai lịch phân việc.

### Đo thời gian tính tích vô hướng và đánh giá hội tụ K-means

Sau khi biên dịch vào `build/` và cài các thư viện Python, chạy từ **PowerShell** ở thư mục gốc. [Script đo](results/report_20261221/measure.py) yêu cầu đường dẫn đầu ra chưa tồn tại.

```powershell
$out = "results/scratch/tich-vo-huong-va-hoi-tu-$(Get-Date -Format 'yyyyMMdd-HHmmss')"
python results/report_20261221/measure.py "$out"
```

Script ghi thông tin môi trường, chạy kiểm thử, đo hai bài và gọi `plot.py` cho từng thư mục con.

- `dot/` chứa kết quả với 5, 10 và 20 triệu phần tử ở 1, 2, 4 và 8 luồng. Mỗi tiến trình gọi thử cả ba hàm trước khi đo.
- `convergence/` chứa kết quả với `n = 100000`, `d = k = 16`, `max_iter = 300` và `tol = 1e-8`. Mỗi cách khởi tạo dùng bản tuần tự và bản `local` 4 luồng với lịch tĩnh.

## Thuật toán và thiết kế song song

[K-means tuần tự](src/kmeans_seq.cpp) và [K-means OpenMP](src/kmeans_omp.cpp) gán mỗi điểm cho tâm gần nhất theo bình phương khoảng cách Euclid. Nếu hai tâm cách đều, chương trình chọn tâm có chỉ số nhỏ hơn. Cụm rỗng giữ nguyên tâm cũ. Khi `tol >= 0`, chương trình dừng sớm nếu tổng bình phương độ dịch chuyển của các tâm nhỏ hơn `tol`.

| Bước PCAM | K-means | Tích vô hướng |
|---|---|---|
| Phân hoạch | Chia theo điểm dữ liệu | Chia theo chỉ số phần tử |
| Trao đổi | Cộng tổng tọa độ và số điểm của từng cụm | Cộng các tích vào tổng |
| Gom nhóm | Với `local`, mỗi luồng tích lũy vào bảng riêng có đệm rồi gộp các bảng | Với `reduction`, mỗi luồng tích lũy tổng riêng |
| Ánh xạ | Bước gán dùng `schedule(runtime)` với lịch tĩnh hoặc động. Các vòng cộng dồn dùng lịch tĩnh. | Hai bản OpenMP chia vòng lặp theo `schedule(static)` |

[Chương trình K-means](src/main.cpp) hỗ trợ `--variant seq|atomic|critical|local|nosync`. `atomic` bảo vệ từng phép cộng, `critical` bảo vệ cả đoạn cập nhật cho một điểm, còn `local` hạn chế tranh chấp bằng các bảng riêng. `nosync` chỉ dùng để minh họa lỗi và không ghi CSV. [Chương trình tích vô hướng](src/dot_bench.cpp) đo cả ba hàm trong [dot_product.cpp](src/dot_product.cpp).

[Hàm sinh dữ liệu](src/data_gen.cpp) tạo các cụm Gaussian trong RAM với `sigma = 1.0`. Chương trình hỗ trợ [Random và K-means++](src/init.cpp), gọi K-means++ với một luồng để giữ cùng tâm ban đầu khi thay đổi số luồng tính toán. [CSV mẫu 200 điểm hai chiều](data/sample/blobs_n200_d2_k4.csv) phục vụ kiểm tra nhập xuất. [Dữ liệu giả](data/sample/fake_benchmark/) chỉ dùng cho kiểm thử thống kê.

## Môi trường thực nghiệm

Thông số theo Bảng 4.1 của báo cáo và nhật ký từng đợt. Cả hai đợt đo dùng CMake Release, Ninja, `OMP_DYNAMIC=FALSE` và `seed = 42`. Dòng lệnh biên dịch có các cờ `-O3 -DNDEBUG -std=c++17 -Wall -Wextra -O3 -fopenmp`.

| Thành phần | Hiệu năng K-means (19/12/2026) | Tích vô hướng và hội tụ K-means (21/12/2026) |
|---|---|---|
| CPU | Intel Core i5-1240P | AMD Ryzen 5 7520U |
| Lõi vật lý / luồng logic | 12 / 16 | 4 / 8 |
| RAM lắp đặt / khả dụng | 16 GiB / 15,69 GiB | 8 GiB / 7,24 GiB |
| Hệ điều hành | Windows 11 Pro 64-bit, bản dựng 26200 | Windows 10 Pro 64-bit, bản dựng 19044 |
| GCC / CMake | 15.2.0 / 4.2.0 | 16.2.0 / 4.4.4 |
| Python / NumPy / pandas | 3.14.0 / 2.4.0 / 2.3.3 | 3.13.6 / 2.3.5 / 2.3.3 |
| Matplotlib / scikit-learn | 3.10.8 / 1.9.1 | 3.10.0 / 1.8.0 |
| SciPy / threadpoolctl | Nhật ký không ghi phiên bản | 1.16.3 / 3.6.0 |

## Nguồn tham khảo và giấy phép thư viện

- S. P. Lloyd (1982), [Least Squares Quantization in PCM](https://doi.org/10.1109/TIT.1982.1056489).
- D. Arthur và S. Vassilvitskii (2007), *k-means++: The Advantages of Careful Seeding*, SODA, tr. 1027–1035.
- I. Foster (1995), *Designing and Building Parallel Programs*, chương 2 về PCAM.
- OpenMP Architecture Review Board (2021), [OpenMP API 5.2](https://www.openmp.org/spec-html/5.2/openmp.html).

| Thư viện và liên kết đến điều khoản gốc | Giấy phép | Mục đích |
|---|---|---|
| [GNU libgomp](https://github.com/gcc-mirror/gcc/blob/master/libgomp/libgomp.h) | GPL-3.0-or-later với GCC Runtime Library Exception 3.1 | Thực thi OpenMP với GCC |
| [NumPy](https://github.com/numpy/numpy/blob/main/LICENSE.txt), [pandas](https://github.com/pandas-dev/pandas/blob/main/LICENSE) | BSD-3-Clause | Xử lý mảng và tổng hợp CSV |
| [Matplotlib](https://matplotlib.org/stable/project/license.html) | Matplotlib License | Vẽ biểu đồ |
| [scikit-learn](https://github.com/scikit-learn/scikit-learn/blob/main/COPYING), [SciPy](https://github.com/scipy/scipy/blob/main/LICENSE.txt), [threadpoolctl](https://github.com/joblib/threadpoolctl/blob/master/LICENSE) | BSD-3-Clause | Đối chiếu K-means, ghép các tâm tương ứng và giới hạn số luồng trong kiểm thử |
