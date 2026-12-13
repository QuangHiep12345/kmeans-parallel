# Quyết định trước khi chạy Full — 2026-12-14

## Trạng thái

**Dừng trước Full thật.** Đã đọc [pilot 1 triệu điểm](pilot_million_20261214_000303.md) và [đo lại Quick](pilot_retry_20261213_233529.md) trước khi chạy lệnh. Đã chạy `scripts/run_bench.sh --mode full --dry-run` thành công và kiểm tra ma trận từ output; **chưa chạy `--mode full` thật**, chưa tạo batch Full, CSV Full, summary hay biểu đồ Full. Không dùng CSV của các pilot làm kết quả Full.

## Vì sao dừng

- Pilot 1 triệu điểm có **21/26** nhóm K-means vượt ngưỡng IQR/median 5%; nhóm `random/local/4/static` là **107.36%**, ví dụ [raw_kmeans.csv:L11](../results/batch_20261214_000303_pilot_million_1279/raw_kmeans.csv#L11) và L37, L63, L89, L115. Cấu hình `random/atomic/4/static` có một lượt `47.916 s` tại [L55](../results/batch_20261214_000303_pilot_million_1279/raw_kmeans.csv#L55). Các số này không cho thấy điều kiện đo ổn định trên ma trận 4/8 thread và cả hai lịch.
- Đợt đo lại Quick còn **15/19** nhóm vượt 5%, gồm cả dot và baseline `random/seq`; xem [báo cáo retry](pilot_retry_20261213_233529.md). Chưa xác định nguyên nhân từ các CSV. Power mode, nhiệt độ, tần số duy trì và tải nền xuyên suốt lần đo không được ghi đầy đủ. Mẫu CPU/RAM trước/sau không đủ xác nhận điều kiện máy ổn định.
- [Ước lượng Full](../results/batch_20261214_000303_pilot_million_1279/analysis/full_estimate.csv) từ phép đo pilot là **31.99 giờ riêng K-means**, khoảng **33 giờ** khi dự trù dot và bước phụ. Khoảng kịch bản **16–97 giờ** là biên lập kế hoạch, không phải khoảng tin cậy hay cận trên. Riêng mức 10 triệu điểm chiếm **20.64 giờ** trong mô hình và chưa được pilot trực tiếp. Một batch dài như vậy không nên khởi chạy khi chất lượng phép đo chưa đạt.
- Working tree ở thời điểm rà vẫn có thay đổi chưa commit; cần đóng băng mã và lưu cờ build/binary của đúng batch trước lần đo chính thức.

## Dry-run đã thực hiện

Lệnh tại root repository trong PowerShell:

```powershell
& 'C:\msys64\usr\bin\bash.exe' scripts/run_bench.sh --mode full --dry-run
```

Exit code `0`. Output đầy đủ nằm ở [full_dry_run_20261214.txt](../build/full_dry_run_20261214.txt). Dòng đầu cho biết `seed=42`, `max_iter=100`, `tol=-1`, 5 lượt đo. Kiểm tra các lời gọi in ra:

| Thành phần | Ma trận / số lượt dự kiến |
|---|---|
| K-means | 8 bộ `(n,d,k)` × 2 init × `(1 seq + 3 variant × 4 thread × 2 schedule)` = **400 cấu hình**; mỗi cấu hình 1 warm-up + 5 đo = **2.400 process**, trong đó 2.000 dòng CSV chính thức |
| Bộ `(n,d,k)` | `(100000,16,16)`, `(1000000,16,16)`, `(10000000,16,16)`, `(500000,4,16)`, `(500000,16,16)`, `(500000,64,16)`, `(500000,16,4)`, `(500000,16,64)` |
| Dot | 2 cỡ `1e6/1e7` × 4 thread `1/2/4/8` × 6 lượt = **48 process** (8 warm-up, 40 đo). Mỗi process xuất seq/reduction/atomic; CSV gom cuối có **18 cấu hình × 5 = 90 dòng** |

Đã kiểm tra 2.400 lệnh K-means nhóm thành đúng 400 tuple, mỗi tuple có 6 lời gọi; 400 lời gọi ghi `warmup/kmeans.csv`, 2.000 ghi `raw_kmeans.csv`. Có đúng 48 lệnh dot; không có `nosync`. Dry-run không tạo thư mục `batch_*_full_*`; tên batch in trong output chỉ là đường dẫn **dự kiến** tại thời điểm dry-run.

## Lệnh tiếp tục khi điều kiện đạt

Từ root repository trong PowerShell, đặt MSYS2 trước WSL Bash trong `PATH` và chọn Python Windows có `pandas`, `numpy`, `matplotlib`. Cấu hình này tránh lỗi shell/Python đã gặp ở pilot:

```powershell
$env:PATH = 'C:\msys64\mingw64\bin;C:\msys64\usr\bin;' + $env:PATH
$env:PYTHON = 'C:/Users/Cong Hau/AppData/Local/Programs/Python/Python314/python.exe'
& 'C:\msys64\usr\bin\bash.exe' scripts/run_bench.sh --mode full --dry-run
& 'C:\msys64\usr\bin\bash.exe' scripts/run_bench.sh --mode full
```

Trước lệnh cuối, cần có một đợt chẩn đoán/đo lại đủ số lượt cho các nhóm phân tán và baseline trong điều kiện máy được ghi nhận; chỉ tiếp tục khi độ phân tán đã chấp nhận được theo ngưỡng nhóm. Ghi power mode, tải nền, nhiệt độ/xung nếu có thể; đóng băng mã nguồn và giữ snapshot `compile_commands.json`/hash binary của batch mới. Khi Full chạy xong, dùng duy nhất `raw_kmeans.csv`, `raw_dot.csv` và staging của **batch Full đó** để kiểm ma trận, baseline, `iters`/`inertia`, sai số dot, IQR/median và dưới 10 ms, rồi tạo summary/hình trong `analysis/` của cùng batch. Không sửa CSV thô hoặc ghép các batch.
