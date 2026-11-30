# Việc 3 (Hoàng Đình Vĩnh Khang): trung vị, speedup, biểu đồ

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md), mục 2.4–2.7 của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md), và mục 5 của đề (*Comparing performance*).

File bạn sở hữu: `scripts/summarize.py`, `scripts/plot.py`, `results/*/results.csv`, các file `.png` trong `results/`.

Hai script chỉ dùng Python 3. `summarize.py` chỉ dùng thư viện chuẩn (`csv`, `statistics`, `pathlib`, `sys`). `plot.py` dùng thêm `matplotlib` (`sudo apt install python3-matplotlib`).

## PR 1: `scripts/summarize.py` (branch `task3-summarize`, bắt đầu ngay)

```bash
python3 scripts/summarize.py may-a     # đọc results/may-a/raw/, ghi results/may-a/results.csv
```

1. **Đọc** 12 file `results/<may>/raw/cpu<p>_thr<t>.txt` với p ∈ {1, 2, 4}, t ∈ {1, 2, 4, 8}. Mỗi file có 3 khối, mỗi khối 7 dòng `khoá=giá trị`, theo thứ tự ở mục 2.4 của bản phân công. Bỏ qua các file `lscpu_*.txt`.
2. **Kiểm tra, sai thì dừng** (in lỗi ra `stderr`, `sys.exit(1)`, không ghi file CSV):
   - thiếu file, hoặc file không đủ đúng 3 khối;
   - `threads=` khác số `t` trong tên file;
   - `matrix_size=` không giống nhau trên cả 12 file;
   - checksum không giống nhau trên cả 36 lần chạy, hoặc khác checksum chuẩn ở bảng 2.2 (ghi bảng này thành một `dict` trong script).
3. **Tính** theo đúng mục 2.6 của bản phân công:
   - `elapsed_s_run1..3` theo thứ tự trong file;
   - `median_*` bằng `statistics.median`, tính riêng cho từng cột;
   - `speedup = median_elapsed(p, 1) / median_elapsed(p, t)`.
4. **Ghi** `results/<may>/results.csv`:
   - dòng tiêu đề **đọc từ `results_template.csv`**, không gõ lại tay;
   - 12 hàng theo đúng thứ tự trong template;
   - thời gian 6 chữ số thập phân (`f"{x:.6f}"`), số context switch là số nguyên, speedup 2 chữ số.
5. In bảng đã ghi ra màn hình để người chạy nhìn qua.

### Thử trước khi có số đo thật

Khi Việc 1 đã merge, trong VM của bạn chạy (bỏ qua chuyện đúng/sai số vCPU, chỉ để có dữ liệu thật mà thử):

```bash
mkdir -p results/thu/raw
for p in 1 2 4; do for t in 1 2 4 8; do
  for r in 1 2 3; do ./matmul 1536 $t; done > results/thu/raw/cpu${p}_thr${t}.txt
done; done
python3 scripts/summarize.py thu
```

Sau đó sửa tay một checksum trong một file, chạy lại: script phải báo lỗi và không ghi CSV. Xoá một file, chạy lại: script phải báo thiếu file. **Không commit `results/thu/`**; xoá nó trước khi `git add`. Ghi các lần thử này vào *How I tested*.

Trước khi Việc 1 merge thì vẫn viết script được, nhưng chỉ thử được với file `cpu*_thr1.txt`.

## PR 2: `scripts/plot.py` (branch `task3-plot`)

```bash
python3 scripts/plot.py
```

Đọc mọi `results/*/results.csv` đang có (`may-a`, `may-b`, bỏ qua thư mục khác), rồi vẽ:

1. **Biểu đồ đề yêu cầu**, mỗi máy một file `results/<may>/elapsed_vs_threads.png`:
   - trục x: số thread 1, 2, 4, 8 (đặt đúng 4 vạch này);
   - trục y: `median_elapsed_s`, đơn vị giây;
   - mỗi số vCPU là **một đường** có marker, chú thích `1 vCPU`, `2 vCPUs`, `4 vCPUs`;
   - tiêu đề ghi tên máy và N.
2. **Biểu đồ so sánh hai máy** `results/compare_machines.png`, chỉ vẽ khi có đủ cả hai máy:
   - 3 ô ngang cho 1, 2, 4 vCPU;
   - trong mỗi ô: trục x là số thread, trục y là `speedup`, hai đường máy A và máy B;
   - thêm một đường nét đứt `ideal = min(t, p)`. Đây là mức speedup tối đa khi chỉ có `p` vCPU, chỉ để so sánh, không phải số đo.

Chữ trên hình bằng tiếng Anh, cỡ chữ đọc được khi chiếu slide. Lưu `dpi=150`. Ảnh là file sinh ra từ script: commit cả ảnh, nhưng ai sửa số thì chạy lại script, không sửa ảnh bằng tay.

Thử bằng `results/thu/` như PR 1, nhân bản thành hai thư mục `may-a` và `may-b` **trong máy bạn** (không commit) để kiểm biểu đồ so sánh.

## PR 3: chạy với số đo thật (branch `task3-results`)

Bắt đầu khi PR số đo của máy A (Hùng) và máy B (Long) đã merge:

```bash
git switch main && git pull && git switch -c task3-results
python3 scripts/summarize.py may-a && python3 scripts/summarize.py may-b && python3 scripts/plot.py
git add results/may-a/results.csv results/may-b/results.csv results/*/elapsed_vs_threads.png results/compare_machines.png
git commit -m "data: summary tables and graphs for both machines"
```

Nếu máy B về muộn thì mở PR cho máy A trước, máy B làm PR sau.

## Trước buổi demo

Bạn là người trình bày biểu đồ. Phải giải thích được:

- công thức speedup và vì sao mốc so sánh là **lần 1 thread trên cùng số vCPU**, không phải lần 1 thread trên 1 vCPU;
- vì sao lấy trung vị mà không lấy trung bình của 3 lần chạy;
- đọc biểu đồ: chỗ nào đường gần như nằm ngang, và điều đó nói lên gì.

Xong khi hai script đã merge và PR 3 có `results.csv` cùng biểu đồ cho cả hai máy.
