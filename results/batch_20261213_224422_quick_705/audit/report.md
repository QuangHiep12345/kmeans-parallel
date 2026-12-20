# Kiểm tra Quick

Đợt: `batch_20261213_224422_quick_705`.
Bằng chứng chi tiết (có số dòng CSV gốc): findings.csv; dispersion.csv; full_estimate.csv.
Ngưỡng: IQR/median >5%; thời gian <10 ms; S>p; inertia rtol=1e-9, atol=1e-12.

| Phạm vi | Bằng chứng | Quyết định |
|---|---|---|
| kmeans matrix | rows=70, configs=14, missing=set(), extra=set(), runs_1_to_5=True | giữ |
| dot matrix | rows=25, configs=5, missing=set(), extra=set(), runs_1_to_5=True | giữ |
| correctness overall | parallel rows checked=60, mismatches=0, max inertia relative difference=2.23967e-15, iters values=[np.int64(10)] | giữ |
| dot correctness | max rel_error=8.54779e-14 | giữ |
| kmeans phase t_init | measurements <10ms=35/70; min=0s; median=0.00600004196s; raw_kmeans.csv rows=[2, 3, 4, 5, 6, 7, 8, 16, 17, 18, 19, 20, 21, 22, 30, 31, 32, 33, 34, 35, 36, 44, 45, 46, 47, 48, 49, 50, 58, 59, 60, 61, 62, 63, 64] | ghi chú: không kết luận riêng pha quá ngắn; t_io=0 do sinh RAM là hợp lệ |
| kmeans phase t_assign | measurements <10ms=0/70; min=0.0510001183s; median=0.112499952s; raw_kmeans.csv rows=[] | giữ |
| kmeans phase t_update | measurements <10ms=22/70; min=0s; median=0.0215004683s; raw_kmeans.csv rows=[2, 7, 8, 9, 21, 22, 23, 28, 29, 36, 37, 42, 43, 44, 50, 51, 56, 58, 63, 64, 68, 71] | ghi chú: không kết luận riêng pha quá ngắn; t_io=0 do sinh RAM là hợp lệ |
| kmeans: variant=atomic,init=kpp,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.218999863s min=0.194999933s max=0.320999861s IQR=0.0299999714s (13.70%); S=0.634704, p=1; rows=[10, 24, 38, 52, 66]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=atomic,init=kpp,n=100000,d=16,k=16,threads=2,schedule=static,chunk=0,seed=42 | t_compute median=0.164000034s min=0.157999992s max=0.290999889s IQR=0.121000051s (73.78%); S=0.847562, p=2; rows=[11, 25, 39, 53, 67]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=atomic,init=random,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.229000092s min=0.19900012s max=0.234000206s IQR=0.0100002289s (4.37%); S=0.650655, p=1; rows=[3, 17, 31, 45, 59]; issues=none | ghi chú: thời gian riêng đạt ngưỡng, nhưng baseline seq phân tán >5%; chưa chốt speedup |
| kmeans: variant=atomic,init=random,n=100000,d=16,k=16,threads=2,schedule=static,chunk=0,seed=42 | t_compute median=0.179999828s min=0.159999847s max=0.305000067s IQR=0.0490000248s (27.22%); S=0.827779, p=2; rows=[4, 18, 32, 46, 60]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=critical,init=kpp,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.134000063s min=0.125s max=0.217000008s IQR=0.0579998493s (43.28%); S=1.03731, p=1; rows=[12, 26, 40, 54, 68]; issues=IQR/median > 5%; speedup > p | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=critical,init=kpp,n=100000,d=16,k=16,threads=2,schedule=static,chunk=0,seed=42 | t_compute median=0.101999998s min=0.0980000496s max=0.207000017s IQR=0.0429999828s (42.16%); S=1.36275, p=2; rows=[13, 27, 41, 55, 69]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=critical,init=random,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.135999918s min=0.123999834s max=0.212999821s IQR=0.0329999924s (24.26%); S=1.09559, p=1; rows=[5, 19, 33, 47, 61]; issues=IQR/median > 5%; speedup > p | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=critical,init=random,n=100000,d=16,k=16,threads=2,schedule=static,chunk=0,seed=42 | t_compute median=0.116999865s min=0.0920000076s max=0.15199995s IQR=0.0410001278s (35.04%); S=1.27351, p=2; rows=[6, 20, 34, 48, 62]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=local,init=kpp,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.156999826s min=0.116999865s max=0.197999954s IQR=0.0290000439s (18.47%); S=0.885352, p=1; rows=[14, 28, 42, 56, 70]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=local,init=kpp,n=100000,d=16,k=16,threads=2,schedule=static,chunk=0,seed=42 | t_compute median=0.0700001717s min=0.0650000572s max=0.111000061s IQR=0.0240001678s (34.29%); S=1.98571, p=2; rows=[15, 29, 43, 57, 71]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=local,init=random,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.15899992s min=0.11500001s max=0.180000067s IQR=0.0599999428s (37.74%); S=0.937108, p=1; rows=[7, 21, 35, 49, 63]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=local,init=random,n=100000,d=16,k=16,threads=2,schedule=static,chunk=0,seed=42 | t_compute median=0.0840001106s min=0.0629999638s max=0.0989999771s IQR=0.0329999924s (39.29%); S=1.77381, p=2; rows=[8, 22, 36, 50, 64]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=seq,init=kpp,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.139000177s min=0.125s max=0.197999954s IQR=0.0270001888s (19.42%); S=1, p=1; rows=[9, 23, 37, 51, 65]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| kmeans: variant=seq,init=random,n=100000,d=16,k=16,threads=1,schedule=static,chunk=0,seed=42 | t_compute median=0.149000168s min=0.121999979s max=0.190999985s IQR=0.0340001583s (22.82%); S=1, p=1; rows=[2, 16, 30, 44, 58]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| dot: variant=atomic,n=10000000,threads=1 | time_s median=0.10800004s min=0.100999832s max=0.141000032s IQR=0.0360000134s (33.33%); S=0.0740753, p=1; rows=[4, 7, 10, 13, 16]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| dot: variant=atomic,n=10000000,threads=2 | time_s median=0.430999994s min=0.355999947s max=0.565999985s IQR=0.131000042s (30.39%); S=0.0185618, p=2; rows=[18, 20, 22, 24, 26]; issues=IQR/median > 5% | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| dot: variant=reduction,n=10000000,threads=1 | time_s median=0.00900006294s min=0.00899982452s max=0.0120000839s IQR=0s (0.00%); S=0.888898, p=1; rows=[3, 6, 9, 12, 15]; issues=some measurements < 10 ms | ghi chú: pilot quá ngắn; tăng workload ở đợt riêng trước kết luận |
| dot: variant=reduction,n=10000000,threads=2 | time_s median=0.00600004196s min=0.0039999485s max=0.00999999046s IQR=0.00199985504s (33.33%); S=1.33335, p=2; rows=[17, 19, 21, 23, 25]; issues=IQR/median > 5%; some measurements < 10 ms | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |
| dot: variant=seq,n=10000000,threads=1 | time_s median=0.00800013542s min=0.00699996948s max=0.010999918s IQR=0.00200009346s (25.00%); S=1, p=1; rows=[2, 5, 8, 11, 14]; issues=IQR/median > 5%; some measurements < 10 ms | chạy lại cả nhóm 5 lần trong đợt riêng; giữ nguyên CSV này |

## Ước lượng Full

400 cấu hình K-means, 2.000 lượt đo + 400 warm-up; 18 cấu hình dot, 90 dòng cuối cùng và 48 process calls kể cả warm-up.
Mô hình: t_assign tỷ lệ n*d*k*iterations; t_update tỷ lệ n*d*iterations; t_init tỷ lệ n*d*k; phần còn lại tỷ lệ n*d. Full=100 vòng, Quick=10 vòng.
p=4/8 chưa đo: kịch bản lạc quan giả sử scale lý tưởng từ p=2; trung tâm giữ nguyên chi phí p=2. Static/dynamic giả sử bằng nhau.
Dot tính cả seq lặp theo thread và warm-up nội bộ. Chưa tính build/CTest/CIM/plot, khởi động tiến trình; t_total chỉ là vùng đo chương trình.
Đây là ngoại suy pilot, không phải số đo Full hoặc khoảng tin cậy. Cache, contention, NUMA, throttling và dynamic có thể làm sai mô hình; hệ số 2 là ngân sách dự phòng, không phải cận trên đảm bảo.
- ideal extra scaling at p4/p8: 13.368 giờ (802.1 phút).
- no extra scaling beyond p2: 18.055 giờ (1083.3 phút).
- 2x central planning budget: 36.110 giờ (2166.6 phút).

Diễn giải: atomic chậm hơn reduction/seq có thể do đồng bộ mỗi phần tử; chưa có profiler để khẳng định. Critical p=1 có S>1 đi cùng độ phân tán cao, chưa đủ kết luận siêu tuyến tính. Dynamic và p=4/8 chưa thuộc Quick nên chưa được xác nhận.
Quyết định: giữ CSV Quick để truy vết/pilot; chưa dùng các cấu hình bị gắn cờ để kết luận hiệu năng. Chạy lại cả nhóm 5 lần ở đợt mới (kèm baseline seq); không loại riêng lần chậm. Chưa tự chạy lại vì chưa thay đổi điều kiện gây nhiễu hoặc workload ngắn.
Trước lần đo lại: cắm nguồn, giữ power mode ổn định, hạn chế tác vụ nền trong phạm vi được phép; ghi lại điều kiện thực tế. Chưa xác định nguyên nhân độ phân tán chỉ từ CSV.
Trước Full nên pilot n=1 triệu và p=4/8 cho atomic/critical/local với cả hai schedule để hiệu chỉnh ngoại suy.
