# Week 4 (đề mới): CPU and Thread Performance — phân công 5 đầu việc

Đề: `Lab4_CPU_Thread_Performance.pdf` (4 trang) kèm `Lab4_CPU_Thread_Starter.zip`. Đề này thay cho đề *Mini Background Job Scheduler* từ ngày 30/11/2026. Code của đề cũ vẫn xem được ở tag `job-scheduler-final`.

Repo bám sát hai file đó:

- `matmul.c`, `Makefile`, `results_template.csv` ở gốc repo là **bản nguyên byte** lấy từ `lab4_starter/` trong zip.
- `docs/starter-README.md` là README gốc trong zip, giữ nguyên không sửa.
- Mục nào dưới đây nói khác đề thì **đề đúng**. Gặp chỗ như vậy thì báo Tuấn Anh để sửa file này.

## 1. Đề yêu cầu gì (tóm tắt mục 3–6 của đề)

1. **Cài đặt (mục 3).** Mở rộng `run_work()` bằng POSIX threads:
   - mỗi thread nhân một dải hàng riêng của C, không có hai thread nào ghi vào cùng một hàng;
   - phải chạy đúng cả khi N không chia hết cho số thread;
   - thread chính chờ mọi thread xong rồi mới đo kết quả;
   - vẫn chạy được với 1 thread (khi đó thread chính tự nhân luôn cũng được).
2. **Kiểm tra (mục 3).** `./matmul 65 1` và `./matmul 65 4` phải ra cùng checksum `09284bcb8d0d3932`. Lưu lại cả checksum tuần tự của N dùng cho thí nghiệm.
3. **Thí nghiệm (mục 5).**
   - Chạy 12 cấu hình: VM 1, 2, 4 vCPU × 1, 2, 4, 8 thread, cùng một N.
   - Mỗi cấu hình chạy 3 lần. Ghi trung vị của từng số đo vào bảng theo mẫu `results_template.csv`.
   - Kiểm tra mọi lần chạy cho cùng checksum.
4. **So sánh (mục 5).**
   - Tính speedup `S(p,t) = T(p,1) / T(p,t)`, với `T` là trung vị `elapsed_s` và mốc là lần chạy 1 thread trên **cùng số vCPU**.
   - Vẽ một biểu đồ thời gian trung vị theo số thread, mỗi số vCPU là một đường.
5. **Thảo luận (mục 6).** Ghi dự đoán **trước khi đo**, rồi dùng số đo để trả lời 4 câu hỏi.
6. **Nộp:** mã nguồn đã sửa và Makefile, N và cấu hình VM đã dùng, bảng kết quả, biểu đồ, câu trả lời ngắn. Không cần báo cáo dài.
7. **Demo 12–15 phút:** giải thích cách chia việc, chạy chương trình, đoán kết quả trước khi đổi số thread, trả lời câu hỏi về code và về hệ điều hành.

Thang điểm: cài đặt đúng 25 · kết quả thí nghiệm 15 · thảo luận nhóm 20 · **hiểu bài cá nhân 40**. Gần một nửa số điểm là hỏi riêng từng người, nên **ai cũng phải tự giải thích được `run_work()` và cả 4 câu thảo luận**.

**Thêm theo lời thầy (30/11/2026):** thầy khuyên chạy trên **hai máy host khác nhau** để so sánh. Nhóm sẽ đo đủ 12 cấu hình trên **máy A** và cả trên **máy B** (xem mục 2.7).

## 2. Giao ước chung (muốn đổi thì mở PR sửa mục này trước)

### 2.1 Phần không được sửa

Đề mục 3 ghi: *"keep the provided input generation, multiplication function, checksum, timing code and compiler options unchanged"*. Cụ thể:

- **không đụng** vào phần sinh ma trận, `multiply_rows()`, `checksum()`, `parse_size()`, phần đo trong `main()`, và `Makefile`;
- **chỉ** sửa thân `run_work()`, và được thêm hàm worker, struct tham số (cùng `#include <pthread.h>`) ngay phía trên nó.

### 2.2 Checksum chuẩn

Đo bằng bản tuần tự gốc trên VM Ubuntu 24.04 arm64, ngày 30/11/2026:

| N | checksum |
|---|---|
| 65 | `09284bcb8d0d3932` (khớp với số in trong đề) |
| 1536 | `b93dafc2091a2325` (khớp với ví dụ trong đề) |

Mọi lần chạy với cùng N, bất kể số thread, số vCPU hay chạy trên máy nào, đều phải ra đúng checksum này.

### 2.3 Kích thước ma trận

Dùng **N = 1536** (đề khuyên dùng) cho cả 12 cấu hình **trên cả hai máy**, để hai máy làm đúng cùng một khối lượng việc.

Trên VM của Tuấn Anh, chạy 1 thread mất khoảng 1,1 s. Đề cho phép tăng N nếu 1 thread chạy dưới khoảng 0,5 s. Nếu một trong hai máy bị như vậy:

1. báo nhóm để chốt N mới **trước khi** đo;
2. dùng N mới cho cả hai máy;
3. thêm checksum của N mới vào bảng 2.2.

### 2.4 Cách chạy chương trình

```bash
make
./matmul <N> <threads>      # N: 1..4096, threads: 1..32, threads <= N
```

Mỗi lần chạy in ra 7 dòng dạng `khoá=giá trị` (ví dụ lấy từ đề):

```
matrix_size=1536
threads=1
checksum=b93dafc2091a2325
elapsed_s=1.916583
cpu_s=1.915904
voluntary_switches=0
involuntary_switches=7
```

Đề bắt biên dịch và chạy trong VM Ubuntu, vì thí nghiệm phải đổi số vCPU. Trên macOS chương trình còn không biên dịch được: khi bật `_POSIX_C_SOURCE`, `struct rusage` không có trường `ru_nvcsw` / `ru_nivcsw` (đã thử với clang của Xcode ngày 30/11/2026).

### 2.5 Thư mục và tên file

`<may>` là `may-a` hoặc `may-b` (xem mục 2.7).

| Đường dẫn | Ai tạo | Nội dung |
|---|---|---|
| `matmul.c` | Việc 1 | chỉ sửa trong phạm vi mục 2.1 |
| `scripts/run_experiments.sh` | Việc 2 | với số vCPU hiện tại của VM, chạy 4 mức thread, mỗi mức 3 lần |
| `results/<may>/raw/cpu<p>_thr<t>.txt` | người đo máy đó | output thô của 3 lần chạy nối liền nhau, giống file `tee cpu2_thr4.txt` trong đề |
| `results/<may>/raw/lscpu_cpu<p>.txt` | script đo, tự sinh | output `lscpu` lúc đo với `p` vCPU |
| `results/<may>/vm-config.md` | người đo máy đó | cấu hình máy host (CPU, số nhân, RAM, hệ điều hành), phần mềm ảo hoá, RAM của VM, và output `nproc`, `lscpu` sau mỗi lần đổi số vCPU |
| `scripts/summarize.py` | Việc 3 | đọc `results/<may>/raw/` rồi ghi ra `results/<may>/results.csv` |
| `results/<may>/results.csv` | Việc 3, sinh bằng script | đúng các cột của `results_template.csv` |
| `scripts/plot.py` | Việc 3 | vẽ biểu đồ đề yêu cầu cho từng máy và một biểu đồ so sánh hai máy |
| `results/<may>/elapsed_vs_threads.png` | Việc 3, sinh bằng script | biểu đồ của đề: thời gian trung vị theo số thread, mỗi số vCPU là một đường |
| `results/compare_machines.png` | Việc 3, sinh bằng script | speedup theo số thread, gồm ba ô cho 1, 2, 4 vCPU; trong mỗi ô có hai đường là máy A và máy B |
| `docs/predictions.md` | Việc 4 | dự đoán; phải **merge trước khi có số đo** |
| `docs/discussion.md` | Việc 4 | trả lời 4 câu thảo luận của đề và thêm một phần so sánh hai máy |
| `docs/report/latex/` | Việc 5 | báo cáo LaTeX theo template HCMUT (như Week 3), xuất `main.pdf` |
| `docs/demo.md` | Việc 5 | kịch bản demo |

File `results_template.csv` ở gốc repo giữ nguyên, không ghi số vào.

### 2.6 Cách tính các cột trong `results.csv`

Đề mục 5 ghi: *"records the median of each measurement over the three executions"*. Cụ thể:

- `elapsed_s_run1..3`: giá trị `elapsed_s` của 3 lần chạy, theo đúng thứ tự chạy.
- `median_*`: trung vị của 3 lần, **tính riêng cho từng cột**. Trung vị của `cpu_s` không nhất thiết rơi vào cùng lần chạy với trung vị của `elapsed_s`.
- `speedup = median_elapsed_s(p, 1) / median_elapsed_s(p, t)`, với cùng `p` và cùng máy. Hàng 1 thread luôn có speedup `1.00`.
- `checksum`: checksum chung của cả 3 lần. Nếu 3 lần không cùng checksum, hoặc khác bảng 2.2, thì script phải dừng và báo lỗi, không được tự chọn một giá trị.
- Thời gian giữ 6 chữ số thập phân như output gốc; speedup giữ 2 chữ số.

### 2.7 Hai máy

| Máy | Người đo | Đo khi nào |
|---|---|---|
| **may-a** | Trọng Hùng (Việc 2) | sau khi Việc 1 và `docs/predictions.md` đã merge |
| **may-b** | Anh Tú, dùng script của Việc 2 | sau khi PR `run_work()` của Long và script đo của Hùng đã merge |

**Đổi ngày 30/11/2026:** máy B lúc đầu là máy Ryzen 7 7840H / Fedora 43 của Phi Long. Nhóm trưởng đồng ý thay bằng laptop i7-13620H (10 nhân, 6P + 4E, 16 luồng), Windows 11, VMware Workstation 26.0.1 của Anh Tú; số đo merge ở PR #14, cấu hình ở `results/may-b/vm-config.md`. Hai máy vẫn khác số nhân và kiểu CPU (4 nhân Tiger Lake so với CPU lai Raptor Lake), cùng phần mềm ảo hoá. Dự đoán ở `docs/predictions.md` mục 3 viết cho máy Ryzen, nên không dùng để kiểm máy B.

Hai máy nên **thật sự khác nhau**: khác hãng CPU, khác kiến trúc (x86-64 / arm64), khác số nhân, hoặc khác phần mềm ảo hoá. Mỗi máy phải cấp được **4 vCPU** cho VM. Nếu máy không đủ thì báo nhóm ngay. Máy dự phòng là MacBook M4 Pro (arm64, 12 nhân) của Tuấn Anh, chạy VM Ubuntu 24.04 arm64 trên VMware Fusion.

Trên mỗi máy, chỉ dùng **một** VM và chỉ thay đổi số vCPU. Mỗi lần đổi: tắt VM → sửa số vCPU trong phần mềm ảo hoá → bật lại → chạy `nproc` và `lscpu` để kiểm tra. RAM và mọi thiết lập khác giữ nguyên. Đóng các ứng dụng không cần thiết ở cả máy host lẫn trong VM.

### 2.8 Luật về số đo

- Mọi con số trong `results/`, `docs/discussion.md` và báo cáo phải lấy từ lần chạy thật.
- Không bịa số, không sửa tay số đo, không chạy lại riêng lần nào "xấu" để giữ lần "đẹp".
- Cần đo lại thì đo lại **cả 3 lần** của cấu hình đó, và ghi lý do vào `vm-config.md` của máy đó.
- Đề mục 6 nói rõ: tốc độ khác nhau giữa các nhóm hay giữa các máy là bình thường, vì *"A guest vCPU is not necessarily a dedicated physical core."* Khi giải thích phải tách rõ điều số đo đã chứng minh với điều chỉ là giả thuyết chưa kiểm chứng.

## 3. Năm đầu việc

| Việc | Người | Làm gì | File sở hữu | Bắt đầu khi |
|---|---|---|---|---|
| 1 | Hoàng Phi Long (`longquawns`) | viết `run_work()` đa luồng và kiểm checksum (máy B do Anh Tú đo, xem mục 2.7) | `matmul.c` | ngay |
| 2 | Lưu Trọng Hùng (`Hungluu1702`) | viết script đo, dựng VM, đo máy A | `scripts/run_experiments.sh`, `results/may-a/raw/`, `results/may-a/vm-config.md` | viết script ngay; đo khi Việc 1 và `docs/predictions.md` đã merge |
| 3 | Hoàng Đình Vĩnh Khang (`ggg-maker-pixel`) | tính trung vị, speedup, vẽ biểu đồ | `scripts/summarize.py`, `scripts/plot.py`, `results/*/results.csv`, các file `.png` trong `results/` | viết script ngay; chạy với số thật khi số đo đã merge |
| 4 | Huỳnh Lương Anh Tú (`AnhTu97ccmk`) | viết dự đoán và trả lời thảo luận; đo máy B | `docs/predictions.md`, `docs/discussion.md`, `results/may-b/raw/`, `results/may-b/vm-config.md` | dự đoán: ngay; thảo luận: khi đã có biểu đồ |
| 5 | Phạm Tuấn Anh (`EigenKai`) | review, merge, báo cáo LaTeX template HCMUT, kịch bản demo, tổ chức tập demo | `README.md`, `docs/demo.md`, `docs/report/` | suốt quá trình |

Hướng dẫn từng bước cho mỗi người nằm trong `docs/huong-dan/`.

Thứ tự merge:

```
Việc 1 run_work ─────┐
Việc 4 predictions ──┼─► Việc 2 số đo máy A ─┐
Việc 2 script đo ────┘   Việc 1 số đo máy B ─┴─► Việc 3 results.csv + biểu đồ ─► Việc 4 discussion ─► Việc 5 demo
Việc 3 viết script: mở PR song song lúc nào cũng được
```

`docs/predictions.md` phải được merge **trước** mọi PR số đo. Đề bắt nhóm dự đoán trước khi đo, và lịch sử commit trên `main` là bằng chứng cho thứ tự đó.

## 4. Trước buổi demo, ai cũng phải tự làm được

1. Giải thích từng dòng của `run_work()`:
   - chia hàng thế nào khi N không chia hết cho số thread;
   - vì sao các thread ghi vào C mà không cần mutex;
   - vì sao phải `pthread_join` xong hết rồi mới kết thúc phần đo.
2. Đổi số thread trên VM, **nói dự đoán trước**, chạy, rồi giải thích kết quả dựa trên `elapsed_s`, `cpu_s` và hai cột context switch.
3. Trả lời 4 câu ở mục 6 của đề mà không cần nhìn `docs/discussion.md`, và nói được hai máy khác nhau ở chỗ nào.
4. Phân biệt điều số đo **chứng minh được** với điều chỉ là **giải thích có thể đúng**. Đề có nhắc: chỉ riêng số context switch thì không chứng minh được nguyên nhân.

Phần mở rộng `fork()` + shared memory ở cuối đề là tuỳ chọn, không tính điểm. Nhóm chỉ làm khi đã xong hết phần trên.
