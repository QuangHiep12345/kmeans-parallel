# Trạng thái bàn giao phần C

## Rà điều kiện Full (2026-12-14)

Đã chạy dry-run Full và kiểm tra đủ ma trận; chưa chạy Full thật vì pilot
1 triệu điểm có 21/26 nhóm IQR/median >5%, Quick retry còn 15/19 nhóm
vượt ngưỡng và thời gian Full dự kiến khoảng 33 giờ. Xem
[quyết định dừng và lệnh tiếp tục](full_readiness_20261214.md).

## Pilot 1 triệu điểm (2026-12-14)

Đã chạy batch K-means riêng tại `n=1,000,000`, 4/8 thread, `static`/`dynamic`,
hai init và baseline tuần tự tương ứng; xem [báo cáo, audit và ước lượng Full](pilot_million_20261214_000303.md).
Đủ 26 cấu hình × 5 lượt, đối chiếu `iters`/`inertia` đạt, nhưng 21/26 nhóm
có IQR/median >5%. Ước lượng lập lịch là khoảng 33 giờ cho Full, với khoảng
kịch bản rộng 16–97 giờ; **Full chưa được chạy**. Batch pilot và CSV thô giữ
riêng, không gộp với Quick hoặc Full.

## Mốc kiểm chứng

Tiếp tục từ [pilot Quick đã hoàn thành](pilot_quick_20261213_230612.md),
đợt `batch_20261213_230612_quick_476`. Lần rà này không chạy lại Quick hoặc
Full, không thay thuật toán, giao diện CLI, schema CSV hay ma trận thí nghiệm.
Báo cáo pilot được giữ nguyên như bằng chứng lịch sử; số dòng mã nguồn dẫn
trong báo cáo đó thuộc trạng thái trước các sửa chữa dưới đây.

## Các lỗi có bằng chứng đã sửa

| Hạng mục | Bằng chứng trước sửa | Xử lý |
|---|---|---|
| Hướng dẫn plot | README trỏ input-dir tới results, trong khi CSV do runner nằm trong từng batch | Ví dụ dùng batch Quick hiện có, output dẫn xuất nằm riêng trong build/pilot_replot |
| Metadata theo đợt | README mô tả results/env.txt như vị trí chung | Phân biệt env.txt của từng batch và mặc định của env_info.sh |
| Cảnh báo chất lượng | Pilot có 16/19 nhóm phân tán >5%, ba nhóm dot có phép đo <10 ms nhưng plot.py chưa báo | Thêm cảnh báo IQR/median, thời gian chính ngắn, sai số dot và speedup > số thread; không tự lọc/chạy lại |
| Tính nhất quán staging | collect_staged_dot bỏ qua kiểm tra nếu raw_dot.csv tồn tại | Đối chiếu header và dữ liệu gom với file đã có; khác nhau thì báo lỗi, không ghi đè |
| Chính xác khi đọc số | CSV ghi double nhiều chữ số nhưng pandas dùng parser mặc định | Đọc float_precision=round_trip để giữ giá trị double khi kiểm tra lại |
| Phiên bản thư viện | env.txt pilot chỉ có Python, chưa có numpy/pandas/matplotlib/scikit-learn | env_info.sh ghi thêm phiên bản các gói và PowerShell cho lần thu thập mới; thiếu thì ghi không xác định |
| Cờ build | Runner ghi chuỗi cờ dự kiến với nhãn Build dễ hiểu nhầm là trích từ binary | Đổi nhãn thành Declared build settings; vẫn không tự khẳng định cờ thực tế |
| Tên file metadata | env_info.sh in results/env.txt ngay cả khi dùng --out | Thông báo chung không nêu nhầm đường dẫn |
| Script sinh file dữ liệu | Sơ đồ README liệt kê gen_data.sh nhưng file chưa có | Đánh dấu dự kiến; pipeline hiện gọi gen_blobs trong CLI |
| Đối chiếu thư viện ngoài | Ví dụ build runner chưa có configure rõ ràng | Bổ sung configure Ninja và đường dẫn --exe tương ứng |

Đối chiếu dữ liệu staging có chủ ý yêu cầu đúng nội dung/thứ tự được collector
sinh ra. Nếu người dùng đã sắp xếp lại CSV hoặc staging thì báo lỗi; không sửa
file để bỏ lỗi, cần giữ bộ dữ liệu gốc cùng đợt.

## Kiểm tra đã thực hiện, không benchmark lại

- `python tests/test_plot.py`: 3/3 kiểm thử đạt. Kiểm tra công thức trên dữ liệu
  giả, kết quả dot âm, bốn cảnh báo chất lượng và bảo toàn raw khi staging khác.
- Chạy `plot.py` trên batch pilot cũ, output riêng tại `build/part_c_replot`:
  exit 0, summary có 19 cấu hình, xuất 14 PNG và 14 PDF. Dữ liệu đầu vào và
  analysis/ lịch sử của batch không đổi.
- Kiểm tra cú pháp Bash của run_bench.sh/env_info.sh đạt. Chạy riêng env_info.sh
  với output mới trong build/, không ghi metadata vào batch cũ. Truy vấn được
  PowerShell 5.1.26100.9711, numpy 2.4.0, pandas 2.3.3, matplotlib 3.10.8,
  scikit-learn 1.9.1. Đây là metadata của lần kiểm tra công cụ, không bổ sung
  ngược thành bằng chứng môi trường của pilot trước đó.
- So sánh SHA-256 trước/sau cho 31 file CSV và env.txt hiện có trong results/:
  toàn bộ giữ nguyên. Không tạo audit_quick.py. Không sửa .gitignore,
  CMakeLists.txt hay các thay đổi của nhóm ngoài các đoạn README được sửa có mục tiêu.

## Còn thiếu trước khi chạy và bàn giao chính thức

| Việc | Trạng thái / bước tiếp theo |
|---|---|
| Đợt đo ổn định | Đã đo lại đủ 19 nhóm, năm lần và baseline, với workload dài hơn; xem [pilot retry](pilot_retry_20261213_233529.md). Không còn thời gian chính <10 ms nhưng 15/19 nhóm vẫn phân tán >5%; nguyên nhân chưa xác định, chưa chốt hiệu năng |
| Full | Chưa có bằng chứng Full hoàn tất. Không dùng số liệu Quick để đại diện các mức lớn, p=4/8 hoặc dynamic |
| Cờ build thực tế | env_info.sh vẫn ghi không xác định. Có compile_commands.json trong build-bench-ninja, nhưng build tree có thể bị thay đổi ở lần build sau; cần lưu cờ của đúng lần build khi đóng băng đợt chính thức |
| Tái lập mã nguồn | Pilot ghi working tree dirty. Commit hash riêng không tái lập được mã chưa commit; cần nhóm rà/commit/đóng băng trước đo chính thức |
| Tài liệu đóng góp | CONTRIBUTIONS.md chưa có; nhóm phải xác nhận tên, công việc và commit của từng người, không tự gán đóng góp |
| Nhật ký AI | AI_USAGE.md ghi lần sửa chữa hiện tại; lịch sử các lần trước còn cần người dùng kiểm chứng và bổ sung, không suy diễn lại |
| Báo cáo/slide cuối | Đã có báo cáo pilot và các file kế hoạch; chưa có bằng chứng hoàn tất báo cáo kết quả Full/slide cuối |
| gen_data.sh | Chưa có và không cần cho pipeline sinh RAM hiện tại. Chỉ triển khai nếu nhóm yêu cầu sinh/tải dataset thành file; không tự thêm CLI mới |
| TODO nhóm trong README | Tên thành viên, nguồn/giấy phép và bảng môi trường tổng quan cần nhóm xác nhận; env.txt từng batch là nguồn metadata cụ thể |

Các cảnh báo mới của plot.py chỉ chỉ ra dữ liệu cần xem xét; không chứng minh
nguyên nhân tải nền, throttling, race condition hay lỗi thuật toán. Không tự
thay quy ước thí nghiệm, ngưỡng kết quả hoặc bỏ các lần chạy chậm.
