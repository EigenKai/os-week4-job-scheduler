# Việc 1 (Hoàng Phi Long): `common.h`, CSV parser, workload, Makefile, README

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md) (cách tạo branch và PR) và mục 2 của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md) (giao ước).

**Việc của bạn nằm trên đường găng:** ba người kia chưa ghép được gì cho tới khi PR 1 dưới đây được merge. Làm PR 1 trước tiên, càng sớm càng tốt.

File bạn sở hữu: `src/common.h`, `src/csv_parser.c`, `workloads/`, `Makefile`, `README.md`. Riêng PR 1 bạn được tạo thêm bản tạm cho `src/main.c`, `src/worker_pool.c`, `src/scheduler.c`, `src/metrics.c`, `tests/test_scheduler.c`; sau PR đó, các file này thuộc về người khác.

## PR 1: khung để `make` chạy được (branch `task1-skeleton`)

```bash
git switch main && git pull && git switch -c task1-skeleton
```

### `src/common.h`

Chép đúng mục 2.3, thêm mấy điểm sau:

- Include guard (`#ifndef COMMON_H` / `#define COMMON_H` / `#endif`) và `#include <pthread.h>`.
- Bọc `AGING_INTERVAL` để Việc 3 thử giá trị khác bằng cờ biên dịch mà không sửa file:

  ```c
  #ifndef AGING_INTERVAL
  #define AGING_INTERVAL 2
  #endif
  ```

- Đủ khai báo hàm của cả bốn nhóm ở mục 2.3, đúng từng chữ ký (gồm tham số `int now` của `scheduler_get_next_job` và `dispatcher_assign_job`).

### Bản tạm (stub)

Mỗi hàm trong `common.h` phải có thân ở đúng file của nó, để link được. Thân chỉ trả giá trị mặc định. Vì `-Wextra` cảnh báo tham số không dùng, mỗi tham số ghi `(void)tên;`:

```c
/* src/scheduler.c — STUB, Việc 3 sẽ thay */
#include "common.h"

void ready_queue_push(job_t *job) { (void)job; }
int  ready_queue_size(void) { return 0; }
job_t *scheduler_get_next_job(policy_t policy, int now) { (void)policy; (void)now; return NULL; }
int  parse_policy(const char *s, policy_t *out) { (void)s; (void)out; return -1; }
const char *policy_name(policy_t p) { (void)p; return "?"; }
```

Làm tương tự cho:

- `src/worker_pool.c`: `sim_now` trả 0; `sleep_until_tick`, `dispatcher_assign_job`, `run_simulation` thân rỗng; `worker_loop` trả `NULL`.
- `src/metrics.c`: `print_summary` thân rỗng.
- `src/main.c`: `int main(void) { puts("scheduler: not implemented yet"); return 0; }` (nhớ `#include <stdio.h>`).
- `src/csv_parser.c`: tạm thời `load_jobs` trả `-1` (PR 2 mới viết thật).
- `tests/test_scheduler.c`: `#include "../src/common.h"` và một `main` in `"no tests yet"` rồi trả 0.

### `Makefile`

```make
CC     = gcc
CFLAGS = -Wall -Wextra -O2 -pthread
SRC    = $(wildcard src/*.c)

all: scheduler

scheduler: $(SRC) src/common.h
	$(CC) $(CFLAGS) $(SRC) -o $@

tests/test_scheduler: tests/test_scheduler.c src/scheduler.c src/common.h
	$(CC) $(CFLAGS) tests/test_scheduler.c src/scheduler.c -o $@

test: tests/test_scheduler
	./tests/test_scheduler

clean:
	rm -f scheduler scheduler_tsan tests/test_scheduler

.PHONY: all test clean
```

Dòng lệnh dưới mỗi đích phải thụt bằng **Tab**, không phải dấu cách. Đích `test` chỉ link `scheduler.c` để unit test của Việc 3 không cần thread.

### `workloads/sample.csv`

Chép nguyên 6 job ở mục 6 của đề, có dòng header:

```
job_id,seller_id,arrival_time,estimated_runtime,priority,job_type
```

### Kiểm rồi mở PR

```bash
make clean && make     # không warning
./scheduler            # in "scheduler: not implemented yet"
make test              # in "no tests yet"
```

Mở PR `chore: add common header, stubs, Makefile and sample workload`, ghi rõ trong body rằng các file stub sẽ do Việc 2/3/4 thay. Nhắn nhóm khi PR này đã merge để mọi người `git pull`.

## PR 2: CSV parser (branch `task1-csv-parser`)

`src/csv_parser.c`, hàm `int load_jobs(const char *path, job_t *jobs, int max_jobs)`:

1. Mở file bằng `fopen`; lỗi thì in `error: cannot open <path>` ra `stderr`, trả `-1`.
2. Đọc từng dòng bằng `fgets`, đếm số dòng (dòng 1 là header). Cắt `\n` và `\r` cuối dòng (file soạn trên Windows có `\r\n`). Dòng trống thì bỏ qua.
3. Dòng 1 phải đúng là header ở trên; khác thì báo lỗi.
4. Tách đúng **6 cột** bằng dấu phẩy. Đừng dùng `strtok`: nó gộp hai dấu phẩy liền nhau, nên dòng thiếu một cột như `1,A,,5,2,report` lọt qua. Tự đếm dấu phẩy hoặc dùng `strchr` lần lượt.
5. Số đọc bằng `strtol` kèm kiểm `endptr`: chuỗi rỗng, `12abc`, `1.5` đều là lỗi.
6. Báo lỗi (ra `stderr`, dạng `error: <path>:<số dòng>: <lý do>`, rồi trả `-1`) khi: sai số cột, số không hợp lệ, `job_id` trùng, `arrival_time < 0`, `estimated_runtime < 1`, `priority < 0`, `seller_id` dài ≥ 32 ký tự hoặc `job_type` dài ≥ 64 ký tự, quá `max_jobs` job, hoặc file không có job nào.
7. Khởi tạo từng job: `start_time = finish_time = -1`, `status = JOB_WAITING`, `worker_id = -1`.
8. Sắp mảng theo `(arrival_time, job_id)` bằng `qsort` rồi trả số job.

Thêm `workloads/bad/`, mỗi file **một lỗi**, tên nói lên lỗi: `missing-column.csv`, `bad-number.csv`, `duplicate-id.csv`, `negative-arrival.csv`, `zero-runtime.csv`, `negative-priority.csv`, `no-header.csv`, `too-long-type.csv`, `header-only.csv` (có header, không có job).

Kiểm: tạm sửa `main` của bạn **ở máy mình** (không commit) để gọi `load_jobs` và in số job, hoặc viết một file test nhỏ ngoài repo. Với mỗi file trong `bad/`, ghi vào PR dòng lỗi nó in ra. Khi Việc 2 đã merge `main.c` thật thì kiểm lại bằng `./scheduler workloads/bad/<file> fifo 2` (phải in lỗi kèm số dòng và trả mã 1: `echo $?`).

## PR 3: ba workload (branch `task1-workloads`)

`workloads/workload_a.csv`, `workload_b.csv`, `workload_c.csv`, mỗi file 20 job, chép **đúng từng số** ở mục 2.8 (`job_id:arrival/runtime/priority`). Workload C: job 9–20 đều runtime 4, priority 1, arrival lần lượt 1, 2, …, 12. Bạn tự chọn `seller_id` (A–D) và `job_type` (lấy từ danh sách trong đề).

Kiểm chép đúng bằng một lệnh, so với chuỗi trong mục 2.8:

```bash
tail -n +2 workloads/workload_a.csv | awk -F, '{printf "%s:%s/%s/%s ", $1,$3,$4,$5} END{print ""}'
```

Dán output của lệnh này cho cả ba file vào phần *How I tested*.

## PR 4: README (branch `task1-readme`)

Làm khi Việc 2 và Việc 4 đã merge (cần lệnh chạy và `check.sh` thật). Thay phần *Build and run* trong `README.md`:

- Cách build: `make`, và lệnh tương đương `gcc -Wall -Wextra -O2 -pthread src/*.c -o scheduler`.
- Cách chạy: `./scheduler <jobs.csv> <fifo|sjf|priority|aging> <workers>`, kèm một ví dụ output ngắn **chép từ lần chạy thật**.
- Mô tả ba workload: mỗi cái dựng để làm lộ ra hiệu ứng gì (lấy từ mục 2.8).
- Cách chạy `make test`, `scripts/check.sh`, `scripts/run_all.sh`.
- Giữ bảng ai sở hữu file nào.

## Đoạn báo cáo (branch `task1-report`)

`docs/report/task1-input-and-workloads.md`, tiếng Anh, nửa tới một trang: định dạng CSV và các lỗi parser bắt được; vì sao chọn số liệu của ba workload, mỗi workload làm lộ ra hiệu ứng nào (cân bằng / convoy effect / starvation theo priority).

## Xong khi

- `make` dựng được không warning, từ PR 1 trở đi.
- Mọi file trong `workloads/bad/` bị bắt, báo đúng số dòng, mã thoát 1.
- Ba workload khớp từng số với mục 2.8.
- README chạy theo được từ đầu trên một máy sạch.
