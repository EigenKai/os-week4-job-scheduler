# Việc 3 (Hoàng Đình Vĩnh Khang): chính sách định thời FIFO, SJF, Priority, Aging

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md) (cách tạo branch và PR) và mục 2.3, 2.5 của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md).

File bạn sở hữu: `src/scheduler.c`, `tests/test_scheduler.c`. Phần này chiếm 25 điểm (chính sách định thời).

**Bắt đầu khi:** PR 1 của Việc 1 đã merge (có `common.h`, stub và `make test`). Trong lúc chờ, đọc slide chương 5 (FCFS, SJF, Priority, starvation, aging).

## PR 1: ready queue và bốn policy (branch `task3-policies`)

```bash
git switch main && git pull && git switch -c task3-policies
```

Thay stub trong `src/scheduler.c`:

1. **Ready queue**: `static job_t *queue[MAX_JOBS]; static int queue_len;`.
   - `ready_queue_push(job)`: thêm vào cuối.
   - `ready_queue_size()`: trả `queue_len`.
   - Mọi hàm ở đây được gọi khi Việc 2 **đang giữ `queue_mutex`**, nên bạn không khoá gì thêm.
2. **Một hàm so sánh cho mỗi policy**, cùng kiểu `int cmp(const job_t *a, const job_t *b, int now)`, trả số âm nếu `a` được chọn trước `b`. Khoá theo đúng bảng mục 2.5:

   | Policy | So theo thứ tự |
   |---|---|
   | FIFO | `arrival_time`, rồi `job_id` |
   | SJF | `estimated_runtime`, `arrival_time`, `job_id` |
   | Priority | `priority` (nhỏ hơn thắng), `arrival_time`, `job_id` |
   | Aging | `priority - (now - arrival_time) / AGING_INTERVAL` (chia nguyên), `arrival_time`, `job_id` |

   Có `job_id` ở cuối nên hai job không bao giờ hoà nhau, kết quả không phụ thuộc thứ tự trong mảng.
3. **`scheduler_get_next_job(policy, now)`**: chọn hàm so sánh theo `policy`, quét tuyến tính **một vòng chung** tìm job nhỏ nhất, gỡ nó khỏi mảng (đổi chỗ với phần tử cuối rồi giảm `queue_len` là được), trả về. Hàng rỗng trả `NULL`. Đừng viết bốn vòng quét gần giống nhau.
4. **`parse_policy(s, out)`**: nhận đúng `fifo`, `sjf`, `priority`, `aging` (chữ thường), trả 0; chuỗi khác trả -1.
5. **`policy_name(p)`**: trả `"FIFO"`, `"SJF"`, `"Priority"`, `"Aging"`.

`scheduler.c` **không được gọi hàm nào trong `worker_pool.c`**: `make test` chỉ link `scheduler.c` với file test, gọi sang sẽ báo `undefined reference`.

## PR 2: unit test (branch `task3-tests`, hoặc gộp chung PR 1)

`tests/test_scheduler.c`, không dùng thread. Tự dựng vài `job_t`, đẩy vào queue bằng `ready_queue_push`, gọi `scheduler_get_next_job` rồi kiểm `job_id` trả ra. Một macro kiểm nhỏ là đủ:

```c
#include <stdio.h>
#include "../src/common.h"

static int fails = 0, total = 0;
#define CHECK(cond, msg) do { total++; if (!(cond)) { fails++; printf("FAIL: %s\n", msg); } } while (0)

int main(void) {
    /* ... các ca test ... */
    printf("%d/%d passed\n", total - fails, total);
    return fails ? 1 : 0;
}
```

Sau mỗi ca, rút cạn queue (gọi `scheduler_get_next_job` tới khi `NULL`) để ca sau bắt đầu từ hàng rỗng. Các ca phải có:

- Hàng rỗng trả `NULL`, với cả bốn policy.
- FIFO: job đến trước thắng; hoà `arrival_time` thì `job_id` nhỏ thắng.
- SJF: runtime nhỏ thắng; hoà runtime thì `arrival_time`, rồi `job_id`.
- Priority: priority nhỏ thắng; hoà priority thì `arrival_time`, rồi `job_id`.
- Aging: ở `now = 10`, job priority 3 đến lúc 0 (hiệu dụng 3 − 10/2 = −2) thắng job priority 1 đến lúc 10 (hiệu dụng 1). Thêm một ca ngược lại: chờ chưa đủ lâu thì priority 1 vẫn thắng.
- Lấy lần lượt cả hàng: thứ tự ra đúng như sắp xếp tay.
- `parse_policy` nhận bốn tên đúng, từ chối `rr`, `FIFO` (chữ hoa), chuỗi rỗng.

Kiểm: `make test` in `N/N passed` và `echo $?` ra 0. Dán output vào PR.

## PR 3: thử `AGING_INTERVAL` (không sửa code, chỉ ghi kết quả)

Khi Việc 2 đã merge worker pool, chạy workload C với Aging ở ba giá trị:

```bash
for k in 1 2 5; do
  gcc -Wall -Wextra -O2 -pthread -DAGING_INTERVAL=$k src/*.c -o /tmp/sched_k$k
  /tmp/sched_k$k workloads/workload_c.csv aging 4 | grep -E 'Average waiting time|Starvation-risk|Max waiting'
done
```

(`common.h` bọc `AGING_INTERVAL` bằng `#ifndef` nên cờ `-D` ghi đè được.) Kết quả thật đưa vào đoạn báo cáo bên dưới. Muốn đổi giá trị mặc định 2 thì mở PR sửa mục 2.3 của bản phân công, đừng tự đổi trong code.

## Đoạn báo cáo (branch `task3-report`)

`docs/report/task3-policies.md`, tiếng Anh, nửa tới một trang, bám slide chương 5:

- Mô tả bốn policy và luật hoà.
- SJF tối ưu thời gian chờ trung bình khi mọi job có mặt cùng lúc; vì sao điều đó không còn chắc đúng khi job đến rải rác.
- Vì sao Priority gây starvation; Aging chữa nó thế nào.
- Ảnh hưởng của `AGING_INTERVAL` 1 / 2 / 5 trên workload C, với số từ lần chạy thật ở PR 3.

## Xong khi

- `make test` qua hết, không warning.
- `scripts/check.sh` (Việc 4) khớp với cả bốn policy.
