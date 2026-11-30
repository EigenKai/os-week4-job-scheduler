# Việc 2 (Lưu Trọng Hùng): worker pool, đồng bộ, dispatcher, `main`

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md) (cách tạo branch và PR) và **toàn bộ mục 2.4** của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md). Mục 2.4 là bản thiết kế cho phần của bạn; file này chỉ chia thứ tự làm.

Đây là việc nặng điểm nhất (worker pool 20 + đồng bộ 15). File bạn sở hữu: `src/worker_pool.c`, `src/main.c`.

**Bắt đầu khi:** PR 1 của Việc 1 (`common.h` + stub + Makefile) đã merge. Trong lúc chờ, đọc mục 2.4 và slide chương 6 (mutex, condition variable).

## PR 1: `main.c` (branch `task2-main`)

```bash
git switch main && git pull && git switch -c task2-main
```

`main(int argc, char **argv)`:

1. `argc != 4` → in usage ra `stderr`: `usage: ./scheduler <jobs.csv> <fifo|sjf|priority|aging> <workers>`, trả 1.
2. `parse_policy(argv[2], &policy)` khác 0 → báo policy lạ, trả 1.
3. `workers` đọc bằng `strtol` kèm kiểm `endptr`; ngoài 1–64 (`MAX_WORKERS`) → báo lỗi, trả 1.
4. `n = load_jobs(argv[1], jobs, MAX_JOBS)`; `n < 0` → trả 1 (parser đã in lỗi).
5. `run_simulation(jobs, n, policy, n_workers, workers);`
6. `print_summary(argv[1], policy, jobs, n, workers, n_workers);` rồi trả 0.

`jobs` và `workers` khai báo `static` (mảng cỡ `MAX_JOBS`, `MAX_WORKERS`), tránh đặt mảng lớn trên stack.

Kiểm: `./scheduler`, `./scheduler x.csv rr 2`, `./scheduler workloads/sample.csv fifo 0`, `... fifo 65`, `... fifo abc` đều in lỗi và `echo $?` ra 1. PR này nhỏ, mở sớm để nhóm có `main` thật.

## PR 2: worker pool (branch `task2-worker-pool`)

Toàn bộ trong `src/worker_pool.c`, theo đúng mục 2.4:

1. **Biến dùng chung** (`static`): `queue_mutex` và `job_available` (khởi tạo bằng `PTHREAD_MUTEX_INITIALIZER` / `PTHREAD_COND_INITIALIZER`), `t0` (`struct timespec`), con trỏ `jobs`, `n_jobs`, `next_arrival`, `policy`.
2. **`sim_now()`**: `clock_gettime(CLOCK_MONOTONIC, &now)`, tính số đơn vị kể từ `t0` (1 đơn vị = `TIME_UNIT_US` = 100 000 µs), **làm tròn tới số nguyên gần nhất** (cộng nửa đơn vị rồi chia nguyên).
3. **`sleep_until_tick(tick)`**: lặp: đọc đồng hồ, tính còn bao lâu tới `t0 + tick × 0,1 s`; ≤ 0 thì thoát; còn lại thì `nanosleep` phần đó. Không dùng `usleep(runtime * 100000)` và không dùng `clock_nanosleep` (macOS không có). Mục 2.4 ý 2 giải thích vì sao.
4. **`admit_arrivals(now)`** (`static`, gọi khi đang giữ khoá): `while (next_arrival < n_jobs && jobs[next_arrival].arrival_time <= now) ready_queue_push(&jobs[next_arrival++]);`. Mảng đã được parser sắp theo `(arrival_time, job_id)` nên thứ tự đúng sẵn.
5. **`dispatcher_assign_job(worker, job, now)`** (gọi khi đang giữ khoá): đặt `status = JOB_RUNNING`, `start_time = now`, `finish_time = now + estimated_runtime`, `worker_id`; in đúng mẫu log của mục 2.6:

   ```
   [time=0] Worker 0 starts Job 1 seller=A runtime=8 priority=2
   ```

6. **`worker_loop(arg)`**: `arg` là `worker_t *` của chính worker. Chép khung ở mục 2.4 ý 5. Sau khi khoá lại lúc xong job: `status = JOB_DONE`, `busy_time += estimated_runtime`, in `[time=<finish>] Worker <id> finishes Job <id>`, rồi quay lên đầu vòng lặp (lần lặp sau gọi `admit_arrivals(now)` với `now = finish_time`).
7. **`run_simulation(...)`**, chạy trên thread `main`, đóng vai submitter:
   - Gán các biến dùng chung, `next_arrival = 0`, `workers[i].worker_id = i`, `busy_time = 0`.
   - Lấy `t0` **trước** khi tạo thread. Tạo `n_workers` thread bằng `pthread_create`; kiểm mã trả về.
   - Với mỗi giá trị `arrival_time` khác nhau theo thứ tự tăng: `sleep_until_tick(arrival)`, khoá, `admit_arrivals(arrival)`, `pthread_cond_broadcast(&job_available)`, mở khoá.
   - Hết job: khoá, broadcast thêm một lần, mở khoá, rồi `pthread_join` mọi worker; kiểm mã trả về.

Ba quy tắc không được phá:

- **Không bao giờ ngủ khi đang giữ `queue_mutex`.** `sleep_until_tick(job->finish_time)` nằm sau `pthread_mutex_unlock`.
- **Mỗi lần giữ khoá chỉ lấy `now` một lần** (mục 2.4 ý 3). Không gọi `sim_now()` lần thứ hai giữa `admit_arrivals`, `scheduler_get_next_job` và `dispatcher_assign_job`.
- **`pthread_cond_wait` luôn nằm trong vòng `while`**, không phải `if`: thread có thể bị đánh thức mà hàng đợi vẫn rỗng.

**Trong lúc Việc 3 và Việc 4 chưa merge:** ở máy mình, tạm thay stub `scheduler_get_next_job` bằng bản FIFO đơn giản và `print_summary` bằng bản in các dòng `JOB,...`, để chạy thử. **Không commit** hai file đó (chúng thuộc Việc 3 và 4); trước khi commit chạy `git status` và `git restore src/scheduler.c src/metrics.c`.

## Tự kiểm trước khi mở PR 2

```bash
make clean && make
./scheduler workloads/sample.csv fifo 2
```

1. Năm dòng đầu log phải khớp log mẫu ở mục 8 của đề (số hiệu worker có thể khác). Thời điểm start → finish của Job 1…6 phải là `0→8, 1→3, 3→4, 4→10, 8→11, 10→20` (bảng ở mục 2.7).
2. Chạy với 1, 2, 4 và **64** worker: không treo; worker thừa tự thoát.
3. Một CSV chỉ có một job; một CSV có job đến muộn (`arrival_time = 30`): worker phải ngủ chờ, được đánh thức, chạy đúng `[time=30]`.
4. Với mọi job: `start_time >= arrival_time`. Nếu thấy job bắt đầu trước khi đến thì có lỗi ở `now`.
5. **ThreadSanitizer**, cho sample và cả ba workload:

   ```bash
   gcc -fsanitize=thread -g -O1 -pthread src/*.c -o scheduler_tsan
   ./scheduler_tsan workloads/workload_a.csv fifo 4
   ```

   Không được có dòng `WARNING: ThreadSanitizer`. Dán lệnh và kết quả vào *How I tested*. (Trên VM arm64 nếu TSan báo lỗi `unexpected memory mapping`, chạy `setarch $(uname -m) -R ./scheduler_tsan ...`.)

Khi Việc 4 đã merge `scripts/check.sh` thì chạy nó; mọi dòng phải `PASS`. Lệch thì cùng Anh Tú tìm xem lỗi ở C hay ở Python.

## Đoạn báo cáo (branch `task2-report`)

`docs/report/task2-worker-pool.md`, tiếng Anh, nửa tới một trang:

- Critical section nằm ở đâu, `queue_mutex` bảo vệ những gì.
- Vì sao worker rảnh ngủ bằng condition variable thay vì vòng lặp kiểm tra liên tục (busy-waiting).
- Vì sao lệnh ngủ "chạy job" nằm ngoài khoá.
- Scheduler, dispatcher, worker nằm ở hàm nào, tương ứng khái niệm nào của HĐH (bảng ở mục 4 của đề).
- Một câu về chỗ khác đề: ngủ tới mốc tuyệt đối thay cho `usleep`, và `now` được truyền vào hai hàm.

## Xong khi

- Biên dịch không warning; TSan sạch cho cả ba workload.
- Mọi cấu hình chạy hết, không treo; mã thoát đúng khi tham số sai.
- `scripts/check.sh` PASS hết.
