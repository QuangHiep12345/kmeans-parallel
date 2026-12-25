# Phân công và đóng góp của nhóm 37

**Học phần Lập trình tính toán song song** · C++17 và OpenMP

Nhóm thực hiện bài chung tính tích vô hướng của hai vectơ và chủ đề 6 về phân cụm K-means song song. Cả ba thành viên cùng viết báo cáo. Lại Thành Nam tổng hợp bài trình chiếu của nhóm.

| Họ và tên | MSSV | GitHub | Phần việc chính |
|---|---|---|---|
| Đinh Quang Hiệp | 20237327 | [@QuangHiep12345](https://github.com/QuangHiep12345) | Khung dự án, dữ liệu, K-means tuần tự và kiểm thử đối chiếu OpenMP |
| Lại Thành Nam | 20237368 | [@namlaithanh412](https://github.com/namlaithanh412) | K-means song song, xử lý tranh chấp, hạn chế chia sẻ giả và kiểm thử tích vô hướng |
| Hoàng Công Hậu | 20237326 | [@conghau13](https://github.com/conghau13) | Tích vô hướng, đo thời gian, điều phối thực nghiệm, kiểm thử bản tuần tự, đối chiếu scikit-learn và tổng hợp số liệu |

## Đinh Quang Hiệp

| Hạng mục | Công việc đã thực hiện | Commit tiêu biểu |
|---|---|---|
| Khung dự án | Khởi tạo cấu trúc thư mục, xây dựng giao diện chung cho K-means và nhập xuất dữ liệu, cấu hình CMake cho C++17 và OpenMP. | [`ffbacb9`](https://github.com/QuangHiep12345/kmeans-parallel/commit/ffbacb9e73719778dcb83a5e9d0802cbeb4f0925) [`6b88c27`](https://github.com/QuangHiep12345/kmeans-parallel/commit/6b88c2707d4b16e29985a9335306875bd3e1f123) [`265052e`](https://github.com/QuangHiep12345/kmeans-parallel/commit/265052ea7d2157731b2b387b1c669c97daede305) |
| Dữ liệu | Viết `gen_blobs` để sinh các cụm điểm Gaussian theo hạt giống cho trước. Cài đặt đọc và ghi dữ liệu nhị phân, CSV và xuất kết quả đo. | [`8452085`](https://github.com/QuangHiep12345/kmeans-parallel/commit/8452085330149161f147ba1eca4a4978522a8cdd) [`dc21d89`](https://github.com/QuangHiep12345/kmeans-parallel/commit/dc21d89c04967b6160c2a00b3b7870fd7c9768be) |
| K-means tuần tự | Cài đặt hai cách khởi tạo tâm Random và K-means++ trong `init_random` và `init_kpp`. Viết `kmeans_seq` làm mốc đối chiếu cho bản OpenMP. | [`e901e5b`](https://github.com/QuangHiep12345/kmeans-parallel/commit/e901e5ba81cbfaaddb558650cc1f2e0054731064) [`ef67974`](https://github.com/QuangHiep12345/kmeans-parallel/commit/ef6797476d38b93e47b7e50a46275527758ee72b) |
| Kiểm thử OpenMP | So sánh các biến thể có đồng bộ với bản tuần tự ở 1, 2, 4 và 8 luồng. Kiểm tra riêng sai lệch do tranh chấp dữ liệu ở `NO_SYNC` với 4 và 8 luồng. | [`b99bfa8`](https://github.com/QuangHiep12345/kmeans-parallel/commit/b99bfa8993f64f951939c7562425a28ad858aa4f) |

Ngày 21/12/2026, Hiệp trực tiếp chạy đợt đo bổ sung trên **máy B**. Kết quả gồm thời gian tính tích vô hướng ở ba kích thước dữ liệu (mục 2.4) và so sánh Random với K-means++ khi bật điều kiện dừng sớm (mục 4.6.2, Bảng 4.10).

## Lại Thành Nam

| Hạng mục | Công việc đã thực hiện | Commit tiêu biểu |
|---|---|---|
| K-means song song | Song song hóa bước gán điểm vào cụm trong `kmeans_omp`, cho phép chọn lịch tĩnh hoặc động. Cài đặt ba cách cộng dồn có đồng bộ (`ATOMIC`, `CRITICAL`, `LOCAL_REDUCE`) và bản `NO_SYNC` để minh họa tranh chấp dữ liệu. | [`1de5855`](https://github.com/QuangHiep12345/kmeans-parallel/commit/1de585516cc0d859b8fa13bb3f11b82d32407790) |
| Bộ nhớ cục bộ | Với `LOCAL_REDUCE`, bố trí bảng tổng tọa độ và bảng đếm riêng cho từng luồng, thêm vùng đệm để hạn chế chia sẻ giả và gộp các bảng sau khi cộng dồn. | [`1de5855`](https://github.com/QuangHiep12345/kmeans-parallel/commit/1de585516cc0d859b8fa13bb3f11b82d32407790) |
| Kiểm tra đầu vào | Kiểm tra con trỏ, kích thước dữ liệu, số vòng lặp và ngưỡng dừng trước khi cấp phát bộ nhớ trong `kmeans_omp`. | [`eb09a6f`](https://github.com/QuangHiep12345/kmeans-parallel/commit/eb09a6f0548cc9c81f28cdb518ec8921e295bd70) |
| Kiểm thử tích vô hướng | Viết `test_dot` để đối chiếu `dot_reduction` và `dot_atomic` với `dot_seq`, đồng thời kiểm tra các cặp vectơ có kết quả biết trước. | [`c6709a8`](https://github.com/QuangHiep12345/kmeans-parallel/commit/c6709a8f3cd3cc6b23eb2077c537a2f610c0c2cb) |

## Hoàng Công Hậu

| Hạng mục | Công việc đã thực hiện | Commit tiêu biểu |
|---|---|---|
| Đo thời gian và tích vô hướng | Xây dựng bộ đo thời gian bằng OpenMP. Cài đặt bản tuần tự, hai bản OpenMP dùng `reduction` và `atomic` cùng chương trình `dot_bench` để đo và ghi kết quả. | [`9139c8e`](https://github.com/QuangHiep12345/kmeans-parallel/commit/9139c8e96ba7750c8eb8ec2baa8d1de187d66907) [`90adc76`](https://github.com/QuangHiep12345/kmeans-parallel/commit/90adc760a3243b8ee5c3d5ad62b47a1c2ad048fd) [`42432a1`](https://github.com/QuangHiep12345/kmeans-parallel/commit/42432a174df1f7fb957d96f99a87c0202fed7ff1) |
| Điều phối K-means | Viết chương trình nhận tham số, chuẩn bị dữ liệu, khởi tạo tâm, gọi bản tuần tự hoặc song song và ghi kết quả ra CSV. | [`89c2422`](https://github.com/QuangHiep12345/kmeans-parallel/commit/89c24222274224d9b141b0bf9ce4ddc4cf36f6d0) [`ab6e46d`](https://github.com/QuangHiep12345/kmeans-parallel/commit/ab6e46dcfc86d6fa850e866e41d1fb79ecdb867f) [`a958857`](https://github.com/QuangHiep12345/kmeans-parallel/commit/a958857e81c44997bf7b7c1ed7820cd43b898d0c) |
| Kiểm thử và đối chiếu | Kiểm thử bản tuần tự với các trường hợp cụm rỗng và điểm cách đều hai tâm. Đối chiếu nhãn, tâm cụm và inertia của các bản C++ với scikit-learn trên cùng dữ liệu và tâm ban đầu. | [`823e0de`](https://github.com/QuangHiep12345/kmeans-parallel/commit/823e0dea59fd10a6f30829b38d7617f08a1e9441) [`da18c1c`](https://github.com/QuangHiep12345/kmeans-parallel/commit/da18c1caf20fbfcf572750c30b3bd869f601f172) |
| Thực nghiệm và thống kê | Viết các script ghi nhận môi trường, chạy nhiều cấu hình, tổng hợp thời gian, tính mức tăng tốc và hiệu suất, vẽ biểu đồ và kiểm thử các phép thống kê. | [`b3d4299`](https://github.com/QuangHiep12345/kmeans-parallel/commit/b3d4299c6cb33445134cf8e40e5336dbe10cfddf) [`e38817a`](https://github.com/QuangHiep12345/kmeans-parallel/commit/e38817aae9453b8525cfe19cd897388ffc4f3f39) [`40816b9`](https://github.com/QuangHiep12345/kmeans-parallel/commit/40816b9159d8dfde1c97ee763dc24853e8a16d7c) [`8fdeed0`](https://github.com/QuangHiep12345/kmeans-parallel/commit/8fdeed063517286a97cc906219e97685f63d6695) |
| Kết quả máy A | Tổng hợp và đưa vào kho kết quả đo K-means ngày 19/12/2026 với 10 vòng Lloyd cố định, dùng trong các mục 4.2–4.5 và 4.6.1 của báo cáo. | [`f1dc8a3`](https://github.com/QuangHiep12345/kmeans-parallel/commit/f1dc8a3bdc8fd18d1d059313d91cc94d286f2637) |
