# Việc 4 (Huỳnh Lương Anh Tú): chỉ số, bản tóm tắt, bộ mô phỏng đối chứng, kiểm tra chéo

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md) (cách tạo branch và PR) và mục 2.4–2.7 của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md).

File bạn sở hữu: `src/metrics.c`, `tools/reference_sim.py`, `scripts/check.sh`.

**Bạn bắt đầu được ngay hôm nay:** `reference_sim.py` không phụ thuộc code C. Nó là "đáp án" độc lập để bắt lỗi của cả nhóm, nên **viết nó mà không nhìn `scheduler.c` hay `worker_pool.c`**.

## PR 1: bộ mô phỏng Python (branch `task4-reference-sim`)

```bash
git switch main && git pull && git switch -c task4-reference-sim
```

`tools/reference_sim.py`, chỉ dùng thư viện chuẩn, không thread. Chạy giống `./scheduler`:

```bash
python3 tools/reference_sim.py workloads/sample.csv fifo 2
```

Thuật toán (mô phỏng theo sự kiện, đúng luật mục 2.4–2.5):

```
t = 0; free = số worker; running = []
while còn job chưa xong:
    1. trả lại worker có job finish == t (đánh dấu job xong, free += 1)
    2. đưa vào ready mọi job có arrival <= t (chưa đưa)
    3. while free > 0 và ready không rỗng:
           chọn job có khoá nhỏ nhất theo policy, với now = t
           start = t; finish = t + runtime; free -= 1
    4. t = thời điểm sự kiện kế tiếp: min(finish nhỏ nhất đang chạy, arrival kế tiếp)
```

- Khoá so sánh y hệt bảng mục 2.5; Aging dùng `AGING_INTERVAL = 2` và chia nguyên (`//`; số chờ luôn ≥ 0 nên `//` của Python và `/` của C cho cùng kết quả).
- Không cần số hiệu worker: `check.sh` không so nó.
- Đọc CSV bằng module `csv`; tên policy in ra là `FIFO`, `SJF`, `Priority`, `Aging`.

Output: chỉ in dòng tên cột, các dòng `JOB,...` (một dòng mỗi job, theo `job_id` tăng dần) và một dòng `RESULT,...`, **đúng định dạng mục 2.6**:

```
JOB,id,arrival,runtime,priority,start,finish,waiting,turnaround
JOB,1,0,8,2,0,8,0,8
...
RESULT,<tên file, không thư mục>,<Policy>,<workers>,<n_jobs>,<total>,<avg_wait>,<avg_tat>,<throughput>,<util>,<starvation_count>,<max_wait>
```

`avg_wait`, `avg_tat`, `util` 2 chữ số thập phân (`util` không có `%` trong dòng `RESULT`), `throughput` 3 chữ số. Ví dụ ở mục 2.6: `RESULT,workload_a.csv,FIFO,4,20,32,6.25,11.40,0.625,78.12,3,18`. Dòng tên cột `JOB,id,arrival,...` **có in**, y như trong khối tóm tắt của C, vì `check.sh` lọc mọi dòng bắt đầu bằng `JOB,` ở cả hai bên.

Phép thử đầu tiên, bảng tính tay ở mục 2.7:

| Lệnh | Start → finish Job 1…6 | Total | Avg wait | Avg TAT | Util |
|---|---|---|---|---|---|
| `sample.csv fifo 2` | 0→8, 1→3, 3→4, 4→10, 8→11, 10→20 | 20 | 1.83 | 6.83 | 75.00 |
| `sample.csv sjf 2` | 0→8, 1→3, 3→4, 7→13, 4→7, 8→18 | 18 | 1.33 | 6.33 | 83.33 |

Thử thêm các con số "dự kiến" ở mục 2.8 (ví dụ workload B, FIFO 4 worker: chờ trung bình 13,6, 16 job starvation-risk). Lệch thì báo lại để cùng xem lại bảng ở mục 2.8, đừng ép code ra đúng số.

## PR 2: `metrics.c` (branch `task4-metrics`)

Thay stub `print_summary(csv_path, policy, jobs, n, workers, n_workers)`. In ra **stdout** đúng khối tóm tắt ở mục 2.6, theo thứ tự: các dòng `Policy:` … `Average waiting short/long:`, một dòng trống, dòng tên cột `JOB,id,arrival,runtime,priority,start,finish,waiting,turnaround`, các dòng `JOB,...` theo `job_id` tăng dần (mảng `jobs` đang sắp theo arrival, nên sắp lại một bản sao hoặc tìm theo id), rồi dòng `RESULT,...`.

Công thức (mục 2.6):

- `waiting = start − arrival`, `turnaround = finish − arrival`.
- `total` = `finish` lớn nhất. Throughput = `n / total`. Utilization = tổng runtime / (`n_workers` × `total`) × 100.
- Starvation-risk khi `waiting * n > 2 * total_runtime` (so số nguyên, để C và Python không lệch vì làm tròn). Dòng `Starvation threshold:` in `2 * total_runtime / n` 2 chữ số.
- `Max waiting time:` in waiting lớn nhất và job đầu tiên (id nhỏ nhất) đạt giá trị đó.
- Short/long: job có `runtime * n <= total_runtime` là short (≤ trung bình), còn lại long. Theo priority: một mục cho mỗi giá trị priority có trong workload, tăng dần.
- Tên file trong `RESULT` lấy phần sau dấu `/` cuối của `csv_path` (`strrchr`).
- Dùng `printf("%.2f")` / `"%.3f"` ở cả C lẫn Python để làm tròn giống nhau.

`metrics.c` chỉ đọc dữ liệu, không khoá: nó chạy sau khi mọi worker đã `join`.

## PR 3: `scripts/check.sh` (branch `task4-check`)

Làm khi Việc 2 và Việc 3 đã merge. Kịch bản:

```bash
#!/usr/bin/env bash
set -u
cd "$(dirname "$0")/.."
make -s || exit 1
fail=0
for wl in workloads/sample.csv workloads/workload_{a,b,c}.csv; do
  for pol in fifo sjf priority aging; do
    for w in 2 4 8; do
      c1=$(./scheduler "$wl" "$pol" "$w" | grep -E '^(JOB|RESULT),')
      c2=$(./scheduler "$wl" "$pol" "$w" | grep -E '^(JOB|RESULT),')
      py=$(python3 tools/reference_sim.py "$wl" "$pol" "$w")
      if [ "$c1" = "$py" ] && [ "$c1" = "$c2" ]; then
        echo "PASS $wl $pol $w"
      else
        echo "FAIL $wl $pol $w"; fail=1
        diff <(echo "$py") <(echo "$c1") | head -20
      fi
    done
  done
done
exit $fail
```

Chạy C **hai lần** mỗi cấu hình để chứng minh kết quả lặp lại y hệt. `chmod +x scripts/check.sh` trước khi commit (`git update-index --chmod=+x` nếu làm trên Windows). Mỗi lần chạy C mất vài giây vì thời gian giả lập là thật (0,1 s/đơn vị), nên cả kịch bản mất khoảng 3–5 phút; bình thường.

Khi báo `FAIL`: cùng người sở hữu phần code đó (Hùng cho worker pool, Khang cho policy) tìm nguyên nhân, kể cả khả năng lỗi nằm ở `reference_sim.py`. **Đừng sửa code của người khác.**

## Đoạn báo cáo (branch `task4-report`)

`docs/report/task4-metrics.md`, tiếng Anh, nửa tới một trang:

- Định nghĩa và công thức từng chỉ số.
- Vì sao ngưỡng starvation là 2 × runtime trung bình, và vì sao so bằng số nguyên.
- Cách kiểm chéo bằng bộ mô phỏng độc lập, và kết quả `check.sh`.
- Giới hạn của cách đo: thời gian logic thay cho thời gian thật; job chỉ ngủ, không thật sự dùng CPU.

## Xong khi

- `reference_sim.py` và `./scheduler` đều ra đúng hai dòng của bảng mục 2.7.
- `scripts/check.sh` in PASS cho cả 48 cấu hình, hai lần chạy liên tiếp.
