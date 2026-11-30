# Week 4: Mini Background Job Scheduler in C, phân công 5 đầu việc

Đề: `Mini_Background_Job_Scheduler_Group_Exercise.pdf` trên LMS (7 trang). Đề không ghi hạn nộp; hỏi giảng viên rồi điền vào đây: **Hạn nộp: ……**

## 1. Nhóm phải làm gì

| Phần đề | Việc cụ thể |
|---|---|
| §5, §8–11 | Chương trình C: worker pool `pthread`, tách scheduler / dispatcher / worker, khoá `queue_mutex` + `job_available` |
| §5 | Chính sách định thời: FIFO bắt buộc; nhóm làm **FIFO, SJF, Priority** (mức "stronger submission"), cộng **Aging** làm bonus |
| §6–7 | Đọc CSV; ba workload A (cân bằng), B (job ngắn lẫn dài), C (nhạy priority) |
| §12 | Mô phỏng thời gian: **Option 2**, 1 đơn vị = 0,1 s |
| §13–14 | Chỉ số: waiting, turnaround, throughput, utilization, starvation-risk; in tóm tắt cuối mỗi lần chạy |
| §14–15 | Bảng so sánh 9 dòng (3 workload × 3 policy, 4 worker) và trả lời 8 câu hỏi phân tích |
| §16 bonus | Làm hai mục: **Aging** và **so sánh 2/4/8 worker**. Bỏ Multi-level queue và cron |
| §18–19 | Nộp: source, `README.md`, ≥ 3 CSV, log mọi lần chạy, báo cáo 4–6 trang |

Thang điểm: worker pool 20 · đồng bộ 15 · chính sách 25 · chỉ số và thí nghiệm 20 · báo cáo 15 · code và README 5 · bonus tối đa +10.

## 2. Giao ước chung: chốt trước khi chia việc

Năm người viết song song, nên ai cũng theo đúng mục này. Muốn đổi điều gì ở đây thì mở PR sửa chính tệp này trước, đừng tự đổi trong code.

### 2.1 Cấu trúc thư mục

```
os-week4-job-scheduler/
├── src/common.h          # Việc 1: kiểu dữ liệu và khai báo hàm dùng chung
├── src/csv_parser.c      # Việc 1
├── src/worker_pool.c     # Việc 2: đồng hồ, submitter, dispatcher, worker_loop
├── src/main.c            # Việc 2
├── src/scheduler.c       # Việc 3: ready queue + 4 policy
├── src/metrics.c         # Việc 4
├── tests/test_scheduler.c  # Việc 3
├── workloads/sample.csv, workload_a.csv, workload_b.csv, workload_c.csv   # Việc 1
├── tools/reference_sim.py  # Việc 4: bộ mô phỏng đối chứng bằng Python
├── scripts/check.sh        # Việc 4: so C với reference_sim
├── scripts/run_all.sh      # Việc 5: chạy mọi cấu hình, lưu log
├── scripts/plot.py         # Việc 5
├── results/logs/*.log, results/summary.csv, results/machine.txt   # Việc 5
├── figures/*.png           # Việc 5
├── docs/report/latex/      # Việc 5: báo cáo LaTeX, chép template từ repo Week 3
├── Makefile, README.md     # Việc 1
└── AGENTS.md, CLAUDE.md, GEMINI.md   # chép từ Week 3, sửa tên bài
```

Đề gợi ý một file `scheduler.c` duy nhất. Nhóm tách thành nhiều file để mỗi người sửa file của mình và không đụng nhau khi merge. `make` sinh ra đúng một binary `./scheduler`; README ghi thêm lệnh tương đương `gcc -Wall -Wextra -O2 -pthread src/*.c -o scheduler`.

### 2.2 Dòng lệnh

```
./scheduler <jobs.csv> <fifo|sjf|priority|aging> <workers>
```

`workers` từ 1 đến 64. Sai số tham số, policy lạ, workers ngoài khoảng hay CSV lỗi thì in usage hoặc lỗi kèm số dòng ra **stderr**, rồi trả mã 1. Mọi output bình thường ra **stdout**.

### 2.3 Kiểu dữ liệu (`src/common.h`)

Lấy nguyên mục 10 của đề, chỉ thêm những trường in đậm:

```c
#define TIME_UNIT_US 100000      /* Option 2: 1 đơn vị thời gian = 0,1 s */
#define MAX_JOBS     256
#define MAX_WORKERS  64
#define AGING_INTERVAL 2         /* cứ chờ 2 đơn vị thì priority hiệu dụng giảm 1 */

typedef enum { JOB_WAITING, JOB_RUNNING, JOB_DONE } job_status_t;
typedef enum { POLICY_FIFO, POLICY_SJF, POLICY_PRIORITY, POLICY_AGING } policy_t;

typedef struct {
    int job_id; char seller_id[32]; int arrival_time; int estimated_runtime;
    int priority; char job_type[64];
    int start_time; int finish_time; job_status_t status;
    int worker_id;               /* ai chạy job này, -1 khi chưa chạy */
} job_t;

typedef struct {
    int worker_id; pthread_t thread;
    int busy_time;               /* tổng runtime đã chạy */
} worker_t;
```

Khai báo hàm, mỗi nhóm hàm do một việc viết:

```c
/* csv_parser.c — Việc 1 */
int  load_jobs(const char *path, job_t *jobs, int max_jobs);   /* trả số job, -1 nếu lỗi */

/* scheduler.c — Việc 3; mọi hàm gọi khi ĐANG giữ queue_mutex */
void   ready_queue_push(job_t *job);
int    ready_queue_size(void);
job_t *scheduler_get_next_job(policy_t policy, int now);       /* lấy ra khỏi queue, NULL nếu rỗng */
int    parse_policy(const char *s, policy_t *out);             /* 0 nếu hợp lệ */
const char *policy_name(policy_t p);                           /* "FIFO", "SJF", "Priority", "Aging" */

/* worker_pool.c — Việc 2 */
int   sim_now(void);                                           /* số đơn vị từ lúc bắt đầu, làm tròn */
void  sleep_until_tick(int tick);                              /* ngủ tới mốc tuyệt đối t0 + tick đơn vị */
void  dispatcher_assign_job(worker_t *worker, job_t *job, int now);
void *worker_loop(void *arg);
void  run_simulation(job_t *jobs, int n, policy_t policy, int n_workers, worker_t *workers);

/* metrics.c — Việc 4 */
void print_summary(const char *csv_path, policy_t policy, const job_t *jobs, int n,
                   const worker_t *workers, int n_workers);
```

`scheduler_get_next_job` và `dispatcher_assign_job` nhận thêm `now` so với đề: Aging cần biết job đã chờ bao lâu, còn dispatcher cần tick logic để ghi `start_time` (mục 2.4). Báo cáo ghi một câu về chỗ khác này.

### 2.4 Mô hình thời gian và đồng bộ

Đây là phần đề bỏ ngỏ. Nhóm chốt như sau để kết quả **lặp lại y hệt giữa các lần chạy** và so được với bộ mô phỏng Python. Ý chính: **thời gian ghi vào job là thời gian logic (số nguyên)**; đồng hồ thật chỉ dùng để ngủ cho đúng nhịp và để biết worker đang rảnh bị đánh thức ở tick nào.

1. **Đồng hồ.** `t0` lấy bằng `clock_gettime(CLOCK_MONOTONIC)` lúc bắt đầu. `sim_now()` = (thời gian thật − `t0`) / 0,1 s, **làm tròn tới số nguyên gần nhất**. Có thêm hàm `sleep_until_tick(int tick)` ngủ tới **mốc tuyệt đối** `t0 + tick × 0,1 s`: lặp `clock_gettime(CLOCK_MONOTONIC)` → tính phần còn lại tới mốc → `nanosleep` phần đó, cho tới khi đã qua mốc (lặp lại cũng xử lý luôn trường hợp bị ngắt bởi `EINTR`). Không dùng `clock_nanosleep(…, TIMER_ABSTIME, …)` vì macOS không có hàm này, mà có người sẽ biên dịch thử trên Mac.
2. **Không dùng `usleep` tương đối.** `usleep(runtime × 100000)` của Option 2 chỉ hứa ngủ *ít nhất* chừng đó. Mỗi lần trễ vài trăm µs tới vài ms; một worker chạy liền 20 job ngắn sẽ dồn trễ qua nửa đơn vị (50 ms), và tick làm tròn bị lệch. Ngủ tới mốc tuyệt đối thì trễ không dồn lại. Tỉ lệ vẫn đúng Option 2 (1 đơn vị = 0,1 s); báo cáo ghi một câu giải thích chỗ khác đề này.
3. **Tick hiện tại của mỗi worker (`now`) lấy theo logic, mỗi lần giữ khoá chỉ lấy một lần:**
   - Worker vừa xong job: `now = job->finish_time`. Không đọc đồng hồ.
   - Worker rảnh vừa bị đánh thức từ `pthread_cond_wait`: `now = sim_now()`. Người đánh thức là submitter, đúng mốc tick tuyệt đối, nên làm tròn ra đúng tick.
   - Cùng một giá trị `now` đó được truyền cho `admit_arrivals(now)`, cho `scheduler_get_next_job(policy, now)` và để gán `job->start_time = now`. **Không gọi `sim_now()` lần thứ hai giữa các bước này.**
   - `finish_time = start_time + estimated_runtime`. Worker ngủ bằng `sleep_until_tick(finish_time)`. Dòng log "finishes" in `job->finish_time`.
4. **Đưa job vào ready queue (`admit_arrivals(now)`).** Hàm này chuyển mọi job có `arrival_time ≤ now` vào ready queue, theo thứ tự `(arrival_time, job_id)`, và không đưa job nào vào hai lần (giữ một chỉ số `next_arrival`). Có **hai** chỗ gọi nó, cả hai đều đang giữ `queue_mutex`:
   - **Thread submitter** (chính thread `main`): với mỗi giá trị `arrival_time` khác nhau, gọi `sleep_until_tick(arrival)`, khoá, gọi `admit_arrivals(arrival)`, `pthread_cond_broadcast(&job_available)`, mở khoá. Hết job thì broadcast thêm một lần rồi `pthread_join` các worker.
   - **Worker**, ngay trước khi chọn job. Nhờ vậy, worker xong việc ở tick `t` vẫn thấy job đến ở tick `t`, dù submitter chưa kịp chạy.
5. **Vòng lặp worker** (khung tham khảo):

   ```c
   int now = 0;
   pthread_mutex_lock(&queue_mutex);
   for (;;) {
       admit_arrivals(now);
       while (ready_queue_size() == 0) {
           if (next_arrival == n_jobs) { pthread_mutex_unlock(&queue_mutex); return NULL; }
           pthread_cond_wait(&job_available, &queue_mutex);
           now = sim_now();                                       /* bị submitter đánh thức */
           admit_arrivals(now);
       }
       job_t *job = scheduler_get_next_job(policy, now);          /* scheduler quyết định */
       dispatcher_assign_job(self, job, now);                     /* dispatcher kích hoạt, in "starts" */
       pthread_mutex_unlock(&queue_mutex);
       sleep_until_tick(job->finish_time);                        /* "chạy" job, không giữ khoá */
       pthread_mutex_lock(&queue_mutex);
       now = job->finish_time;
       /* JOB_DONE, busy_time += runtime, done_count++, in "finishes" */
   }
   ```

   Vì vậy `dispatcher_assign_job` nhận thêm tham số `int now` (sửa chữ ký ở mục 2.3 cho khớp). Không bao giờ ngủ khi đang giữ khoá. Log in trong lúc giữ khoá, nên các dòng không chen vào nhau.
5. **Không preemption.** Job đã chạy thì chạy tới hết, ở cả bốn policy. Round-Robin không làm.
6. **Hai worker rảnh cùng một tick** có thể lấy job theo thứ tự khác nhau ở mỗi lần chạy. Vì vậy cột `Worker` trong log có thể đổi, nhưng tập job bắt đầu ở mỗi tick và mọi chỉ số thì không đổi. `check.sh` chỉ so chỉ số và thời điểm của từng job, không so số hiệu worker.

### 2.5 Bốn policy và luật hoà

Mỗi policy chọn job có khoá nhỏ nhất trong ready queue. Ready queue là mảng con trỏ, quét tuyến tính, vì chỉ có vài chục job.

| Policy | Khoá so sánh, theo thứ tự |
|---|---|
| `fifo` | `arrival_time`, `job_id` |
| `sjf` | `estimated_runtime`, `arrival_time`, `job_id` |
| `priority` | `priority` (nhỏ hơn là ưu tiên hơn), `arrival_time`, `job_id` |
| `aging` | `priority − (now − arrival_time) / AGING_INTERVAL` (chia nguyên), rồi `arrival_time`, `job_id` |

### 2.6 Log và tóm tắt

Log đúng mẫu của đề, thời điểm là thời điểm logic:

```
[time=0] Worker 0 starts Job 1 seller=A runtime=8 priority=2
[time=3] Worker 1 finishes Job 2
```

Tóm tắt cuối mỗi lần chạy, giữ đúng các dòng của đề và thêm vài dòng phục vụ câu hỏi phân tích:

```
Policy: FIFO
Workers: 4
Total jobs: 20
Total simulation time: 32

Average waiting time: 6.25
Average turnaround time: 11.40
Throughput: 0.625 jobs/unit time
Worker utilization: 78.12%
Starvation threshold: 9.00 (2 x average runtime)
Starvation-risk jobs: 3
Max waiting time: 18 (Job 7)
Average waiting by priority: p1=2.10 p2=5.40 p3=11.00
Average waiting short/long: short=3.20 long=14.50

JOB,id,arrival,runtime,priority,start,finish,waiting,turnaround
...                                  (một dòng mỗi job, theo job_id)
RESULT,workload_a.csv,FIFO,4,20,32,6.25,11.40,0.625,78.12,3,18
```

Công thức:

- `total_simulation_time` = `finish_time` lớn nhất (đồng hồ bắt đầu từ 0).
- Throughput = số job xong / `total_simulation_time`.
- Utilization = tổng `estimated_runtime` / (`workers` × `total_simulation_time`).
- Ngưỡng starvation = 2 × runtime trung bình **của workload**, theo đúng ví dụ của đề. Một workload dùng chung ngưỡng cho mọi policy. Job tính là starvation-risk khi waiting **lớn hơn hẳn** ngưỡng. Để C và Python không lệch nhau vì làm tròn số thực, so bằng số nguyên: `waiting * n_jobs > 2 * total_runtime`.
- Job "short" là job có runtime ≤ runtime trung bình; còn lại là "long".
- Số thập phân: trung bình 2 chữ số, throughput 3 chữ số, utilization 2 chữ số kèm `%`.

### 2.7 Phép kiểm đúng sai

**Kiểm tay trên dữ liệu mẫu của đề.** `workloads/sample.csv` chép nguyên 6 job ở mục 6 của đề. Log mẫu ở mục 8 của đề khớp với trường hợp **2 worker**. Tính tay với 2 worker:

| Lệnh | Thời điểm start → finish của Job 1…6 | Total | Avg wait | Avg TAT | Util |
|---|---|---|---|---|---|
| `fifo 2` | 0→8, 1→3, 3→4, 4→10, 8→11, 10→20 | 20 | 1.83 | 6.83 | 75.00% |
| `sjf 2` | 0→8, 1→3, 3→4, 7→13, 4→7, 8→18 | 18 | 1.33 | 6.33 | 83.33% |

Năm dòng đầu log của `./scheduler workloads/sample.csv fifo 2` phải trùng với log mẫu trong đề (số hiệu worker có thể khác).

**Kiểm bằng máy.** `tools/reference_sim.py` (Việc 4) mô phỏng theo từng tick, với đúng luật ở mục 2.4–2.6: ở mỗi tick, trước hết trả worker xong việc, rồi đưa job mới đến vào ready queue, rồi cho từng worker rảnh chọn job. Nó in ra cùng các dòng `JOB,…` và `RESULT,…`. `scripts/check.sh` (Việc 4) chạy cả hai với 4 workload × 4 policy × worker 2/4/8, rồi so từng dòng. **Lệch một dòng nào là có lỗi** ở một trong hai bên, và phải tìm ra lỗi ở bên nào.

### 2.8 Ba workload: đã chốt số

Mỗi workload có **20 job**, seller A–D, job_type lấy từ danh sách của đề. Ba bảng dưới đây đã chạy thử bằng một bản mô phỏng sơ bộ với 4 worker và cho đúng hiệu ứng cần thấy. Việc 1 chép chúng thành CSV, tự chọn `seller_id` và `job_type`. Con số "dự kiến" chỉ để tham khảo; số đưa vào báo cáo phải lấy từ lần chạy thật.

Dạng ghi: `job_id:arrival/runtime/priority`.

- **A, cân bằng.** Runtime 4–6, priority trộn và không liên quan tới runtime, job đến rải trong t = 0–14.
  `1:0/5/2 2:0/4/1 3:1/6/3 4:1/5/2 5:2/5/3 6:3/4/1 7:3/6/2 8:4/5/3 9:5/4/1 10:6/6/2 11:6/5/2 12:7/5/3 13:8/6/1 14:9/4/3 15:9/5/2 16:10/6/1 17:11/4/3 18:12/5/2 19:13/5/1 20:14/6/2`
  Dự kiến: thời gian chờ trung bình gần nhau (FIFO 4,35 · SJF 3,85 · Priority 4,55); FIFO không có job starvation-risk, Priority có 5 job và cả 5 đều priority 3.
- **B, ngắn lẫn dài.** Năm job dài và sáu job ngắn **đến cùng lúc ở t = 0**, job dài mang `job_id` nhỏ hơn; chín job ngắn nữa đến trong t = 2–10. Job dài và job ngắn phải cùng nằm trong hàng đợi: nếu job dài đến lúc hàng đợi còn rỗng thì policy nào cũng chạy nó ngay, và không thấy convoy effect.
  `1:0/18/2 2:0/16/3 3:0/20/1 4:0/15/2 5:0/17/3 6:0/1/1 7:0/2/2 8:0/1/3 9:0/2/1 10:0/1/2 11:0/2/3 12:2/2/2 13:3/1/1 14:4/2/3 15:5/1/2 16:6/2/1 17:7/1/3 18:8/2/2 19:9/1/1 20:10/2/3`
  Dự kiến: FIFO chờ trung bình 13,6, có 16 job starvation-risk, job ngắn chờ trung bình 17,1 (convoy effect). SJF chờ 2,55, job ngắn chờ 0,8, nhưng job dài chờ 7,8 thay vì 3,0.
- **C, nhạy priority.** Bốn job priority 2 dài 6 giữ kín 4 worker từ t = 0; bốn job priority 3 dài 3 đến cùng lúc nhưng phải xếp hàng; rồi mỗi tick một job priority 1 dài 4 đến, trong t = 1–12.
  `1:0/6/2 2:0/6/2 3:0/6/2 4:0/6/2 5:0/3/3 6:0/3/3 7:0/3/3 8:0/3/3 9:1/4/1 10:2/4/1 … 20:12/4/1` (job 9–20 giống nhau, đến lần lượt ở t = 1 … 12)
  Dự kiến: FIFO không có job starvation-risk; Priority có 4 job, đúng bốn job priority 3, chờ tới 18; Aging (`AGING_INTERVAL = 2`) hạ còn 2 job, chờ lâu nhất 10.

Một kết quả đáng đưa vào phần thảo luận: ở workload B, Aging lại **tệ hơn** Priority thường (chờ trung bình 9,8 so với 6,75). Lý do là nó đẩy job dài đã chờ lâu lên trước một loạt job ngắn.

## 3. Năm đầu việc

Theo đúng gợi ý ở mục 17 của đề, chỉ cân lại cho đều: phần chính sách quá nhẹ nên Việc 3 nhận thêm Aging và unit test; phần tính chỉ số nhận thêm việc kiểm tra chéo. **Việc 5 giao cho Tuấn Anh**, kèm review và merge mọi PR. Bốn người còn lại tự chọn Việc 1–4, mỗi người một việc.

Nhận việc ngày 30/11/2026:

| Việc | Người làm | GitHub |
|---|---|---|
| 1 | Hoàng Phi Long | `longquawns` |
| 2 | Lưu Trọng Hùng | `Hungluu1702` |
| 3 | Hoàng Đình Vĩnh Khang | `ggg-maker-pixel` |
| 4 | Huỳnh Lương Anh Tú | `AnhTu97ccmk` |
| 5 | Phạm Tuấn Anh | `EigenKai` |

Ngoài code, mỗi người viết **nửa trang tới một trang** cho báo cáo về phần mình, bằng tiếng Anh, nộp bằng PR file `docs/report/task<N>-*.md`. Việc 5 ghép các đoạn này vào LaTeX. Đề có yêu cầu ai cũng hiểu cả hệ thống, nên trước khi nộp, mỗi người đọc toàn bộ `src/`.

### Việc 1: `common.h`, CSV parser, workload, Makefile, README

Nằm trên đường găng: `common.h` và `Makefile` phải có **trước tiên** thì các việc khác mới ghép vào được.

1. `src/common.h` theo đúng mục 2.3, **stub** cho bốn file `.c` của người khác (`worker_pool.c`, `main.c`, `scheduler.c`, `metrics.c`: mỗi hàm chỉ có thân rỗng hoặc trả giá trị mặc định, `main` in một dòng rồi thoát), cùng `Makefile` (đích đầu tiên là `all`; thêm `clean` và `test`, đích `test` dựng và chạy `tests/test_scheduler`; cờ `-Wall -Wextra -O2 -pthread`). PR này merge đầu tiên; từ đó `make` luôn dựng được, và mỗi người thay stub trong file của mình bằng code thật.
2. `src/csv_parser.c`: bắt buộc có dòng header; mỗi dòng đúng 6 cột. Báo lỗi kèm số dòng khi: thiếu cột, số không hợp lệ, `job_id` trùng, `arrival_time < 0`, `estimated_runtime < 1`, `priority < 0`, chuỗi dài quá cỡ trường, hoặc quá `MAX_JOBS` job. Bỏ qua dòng trống và `\r` cuối dòng (file soạn trên Windows). Trả mảng đã sắp theo `(arrival_time, job_id)`.
3. `workloads/sample.csv` và ba workload theo đúng mục 2.8. Thêm thư mục `workloads/bad/` gồm vài CSV hỏng (mỗi file một lỗi) để thử parser.
4. `README.md`: cách build, cách chạy, mô tả ba workload, cách chạy `check.sh` và `run_all.sh`, bảng ai sở hữu file nào.
5. Đoạn báo cáo: định dạng input, thiết kế ba workload, và workload nào được dựng để làm lộ ra hiệu ứng nào.

**Xong khi:** `make` dựng được, dùng bản tạm cho các phần chưa có; mọi file trong `workloads/bad/` bị bắt và báo đúng số dòng; ba workload chép đúng từng số của mục 2.8.

### Việc 2: worker pool, đồng bộ, dispatcher, `main`

Việc nặng nhất và chiếm nhiều điểm nhất (worker pool 20 + đồng bộ 15).

1. `src/worker_pool.c`: `queue_mutex`, `job_available`, `sim_now()`, `admit_arrivals()`, submitter, `dispatcher_assign_job()` (đặt `JOB_RUNNING`, `start_time`, `worker_id`, in dòng "starts") và `worker_loop()` theo mục 2.4.
2. `src/main.c`: kiểm tham số → `load_jobs` → `run_simulation` → `print_summary`. Kiểm mã trả về của `pthread_create`, `pthread_join` và `clock_gettime`.
3. Trong lúc chờ Việc 3, viết tạm một `scheduler_get_next_job` FIFO, sau đó thay bằng bản thật. Trong lúc chờ Việc 4, viết tạm một `print_summary` chỉ in các dòng `JOB,…`.
4. Tự thử: `sample.csv` với 1, 2, 4 và 64 worker; 64 worker nhiều hơn số job thì các worker thừa phải tự thoát, không treo. Thử workload chỉ có một job, và workload có job đến muộn (ví dụ `arrival_time = 30`) để worker phải ngủ chờ rồi được đánh thức.
5. Chạy một lần với ThreadSanitizer: `gcc -fsanitize=thread -g -O1 -pthread src/*.c -o scheduler_tsan`, cho cả ba workload. Kết quả phải **không có cảnh báo** nào. Ghi lệnh và kết quả vào PR.
6. Đoạn báo cáo: chỗ nào là critical section; vì sao worker ngủ bằng condition variable thay vì vòng lặp kiểm tra liên tục (busy-waiting); vì sao lệnh ngủ "chạy job" nằm ngoài khoá; scheduler, dispatcher và worker nằm ở đâu trong code, và chúng tương ứng với khái niệm nào của HĐH (bảng ở mục 4 của đề).

**Xong khi:** biên dịch không cảnh báo; TSan sạch; chạy hết mọi cấu hình không treo; `check.sh` khớp.

### Việc 3: chính sách định thời (FIFO, SJF, Priority, Aging)

1. `src/scheduler.c`: ready queue (mảng `job_t*` cỡ `MAX_JOBS`), `ready_queue_push`, `ready_queue_size`, `scheduler_get_next_job`, `parse_policy`, `policy_name`, theo bảng ở mục 2.5. Dùng **một hàm so sánh cho mỗi policy** và một vòng quét chung, đừng chép bốn vòng quét.
2. `tests/test_scheduler.c`: test không cần thread. Dựng tay vài ready queue rồi kiểm từng policy chọn đúng job, gồm: hoà runtime, hoà priority, hoà arrival, queue rỗng trả `NULL`, và một ca Aging trong đó job priority 3 đã chờ đủ lâu thắng được job priority 1 vừa đến.
3. Chạy `aging` với workload C và một `AGING_INTERVAL` khác (ví dụ 1 và 5), để báo cáo có một câu về ảnh hưởng của tham số này. Muốn đổi giá trị mặc định 2 thì mở PR sửa mục 2.3.
4. Đoạn báo cáo: mô tả bốn policy; SJF tối ưu thời gian chờ trung bình khi mọi job có mặt cùng lúc, và vì sao điều đó không còn chắc đúng khi job đến rải rác; vì sao Priority gây starvation; Aging chữa starvation như thế nào. Bám slide chương 5.

**Xong khi:** `make test` qua hết; `check.sh` khớp với cả bốn policy.

### Việc 4: chỉ số, bản tóm tắt, bộ mô phỏng đối chứng, kiểm tra chéo

Bắt đầu được ngay từ đầu: `reference_sim.py` không phụ thuộc vào code C.

1. `tools/reference_sim.py`: chỉ dùng thư viện chuẩn của Python, không thread, mô phỏng theo từng tick theo đúng luật ở mục 2.4–2.6, nhận cùng tham số dòng lệnh như `./scheduler`, in đúng các dòng `JOB,…` và `RESULT,…`. Viết độc lập: không nhìn `scheduler.c` khi viết. Bảng tính tay ở mục 2.7 là phép thử đầu tiên cho chính nó.
2. `src/metrics.c`: `print_summary` theo đúng định dạng và công thức ở mục 2.6.
3. `scripts/check.sh`: dựng `./scheduler`, rồi với mỗi (workload gồm cả sample) × (4 policy) × (worker 2, 4, 8): chạy C và `reference_sim.py`, lọc các dòng `JOB,` và `RESULT,`, rồi `diff`. In `PASS` hoặc `FAIL` cho từng cấu hình, và trả mã khác 0 nếu có `FAIL`. Chạy mỗi cấu hình C hai lần để chứng minh kết quả lặp lại y hệt.
4. Khi `check.sh` báo lệch thì cùng người sở hữu phần code đó tìm nguyên nhân, đừng sửa code của người khác.
5. Đoạn báo cáo: định nghĩa và công thức từng chỉ số; vì sao chọn ngưỡng starvation như vậy; giới hạn của cách đo (thời gian logic thay cho thời gian thật, job không thật sự dùng CPU vì chỉ ngủ).

**Xong khi:** `reference_sim.py` và `./scheduler` đều ra đúng hai dòng của bảng ở mục 2.7; `check.sh` PASS hết, kể cả hai lần chạy liên tiếp.

### Việc 5 (Tuấn Anh): thí nghiệm, bảng kết quả, báo cáo LaTeX, review

1. Review và merge mọi PR (repo đã lập, xem mục 4).
2. `scripts/run_all.sh`: chạy 3 workload × 4 policy với 4 worker, cộng 3 workload × 3 policy chính với 2 và 8 worker. Lưu log từng lần vào `results/logs/<workload>_<policy>_w<N>.log`; gom các dòng `RESULT` vào `results/summary.csv`; ghi `results/machine.txt` (`uname -a`, `nproc`). Chạy trên VM Ubuntu 24.04 của lab. Mỗi lần chạy chỉ mất vài giây, và kết quả đã được chứng minh là lặp lại y hệt, nên chạy mỗi cấu hình một lần là đủ.
3. `scripts/plot.py`: biểu đồ cột avg waiting và avg turnaround theo policy cho từng workload; biểu đồ waiting từng job ở workload C (Priority so với Aging), để nhìn thấy starvation; biểu đồ throughput và utilization theo số worker.
4. Báo cáo LaTeX theo template HCMUT của Week 3: chép `docs/report/latex/` (gồm `hcmut.sty`, `Images/`, `Sections/Title.tex`) từ repo Week 3, viết bằng tiếng Anh như Week 3. Phần nội dung dài 4–6 trang theo đề, không tính bìa và mục lục. Bố cục theo mục 19 của đề: Introduction · System Design · Scheduling Policies · Experiment Setup · Results (bảng 9 dòng + biểu đồ) · Discussion (trả lời đủ 8 câu ở mục 15) · Conclusion. Cuối báo cáo có bảng phân công thành viên.
5. Ghép các đoạn `docs/report/task<N>-*.md` của Việc 1–4 vào báo cáo; mọi con số phải lấy từ `results/summary.csv`.
6. Đóng gói nộp: source, README, CSV, `results/logs/`, `report.pdf`. Giải nén thử trên một máy khác, chạy `make && ./scripts/check.sh` thấy PASS rồi mới nộp.

## 4. Repo và quy trình

Repo: https://github.com/EigenKai/os-week4-job-scheduler (public, repo cá nhân của Tuấn Anh). Quy trình như Week 3, luật đầy đủ ở `AGENTS.md`. Hướng dẫn từng bước cho mỗi người (cài đặt, branch, PR, thứ tự làm việc của mình) ở [`docs/huong-dan/`](huong-dan/00-quy-trinh-git-va-pr.md):

1. `git switch main && git pull`, rồi `git switch -c task<N>-<chủ-đề>` (ví dụ `task2-worker-pool`).
2. Commit trên branch đó, `git push -u origin HEAD`.
3. Mở PR vào `main`, reviewer là **`EigenKai` (Tuấn Anh)**. Dừng ở đó; không tự merge.
4. Tuấn Anh review. Cần sửa thì commit tiếp lên cùng branch, PR tự cập nhật.

GitHub chặn bằng máy: `main` không nhận push thẳng, PR cần 1 approval của code owner (`EigenKai`), approval cũ mất hiệu lực khi có commit mới, và **chỉ `EigenKai` được merge** vào `main`.

Clone repo ra ngoài Google Drive (ví dụ `~/Projects/`), vì Drive rải tệp `Icon` vào `.git` và làm hỏng git.

## 5. Thứ tự làm

| Mốc | Việc | Điều kiện để qua mốc |
|---|---|---|
| M0 | Mỗi người nhận việc và được mời vào repo; Việc 1 merge `common.h` + Makefile + `sample.csv` | Mọi người clone được, `make` chạy (cho phép dùng bản tạm) |
| M1 | Việc 1–4 code song song, mỗi người dùng bản tạm cho phần chưa có | PR của từng việc được merge |
| M2 | Việc 4 chạy `check.sh`; ai có code lệch thì sửa | `check.sh` PASS hết; TSan sạch |
| M3 | Việc 5 chạy `run_all.sh`, vẽ biểu đồ; Việc 1–4 nộp đoạn báo cáo | `summary.csv` và `figures/` đã merge |
| M4 | Việc 5 ghép báo cáo LaTeX, cả nhóm đọc lại | PDF 4–6 trang, đủ 8 câu phân tích |
| M5 | Đóng gói, thử trên máy khác, nộp | Trước hạn ít nhất nửa ngày |

## 6. Chưa chốt

- Hạn nộp và cách nộp (LMS hay link GitHub; nộp một file zip hay từng file).
- Có thuyết trình hoặc demo không. Mục 17 của đề nhắc "presentation" trong phần việc của Student 5, nhưng mục 18 không liệt kê nó trong danh sách nộp.
