# Việc 1 (Hoàng Phi Long): `run_work()` đa luồng, rồi đo máy B

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md), mục 1–2 của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md), và mục 3 của đề (*Implementation requirements*).

File bạn sở hữu: `matmul.c` (chỉ trong phạm vi mục 2.1), `results/may-b/`.

Việc của bạn **chặn đường** Việc 2: chưa có `run_work()` thì không ai đo được 2, 4, 8 thread. Làm PR 1 trước tiên.

## PR 1: `run_work()` bằng pthread (branch `task1-pthreads`)

```bash
git switch main && git pull && git switch -c task1-pthreads
```

Chỉ sửa phần từ chú thích `/* TODO ...` tới hết `run_work()`. Thêm `#include <pthread.h>` ở đầu file. Không sửa dòng nào khác (đề cấm, xem mục 2.1).

### Thiết kế

1. **Struct tham số** cho mỗi thread: `const problem_t *p;` cùng `size_t first, last;` (dải hàng `[first, last)`). Phải có `const` vì `run_work()` nhận `const problem_t *`; thiếu `const` thì gcc cảnh báo *discards 'const' qualifier*.
2. **Hàm worker** `static void *worker(void *arg)`: ép `arg` về struct, gọi `multiply_rows(p, first, last)`, trả `NULL`. Worker không được tự cấp phát hay in gì.
3. **Chia hàng**, đúng cả khi N không chia hết cho số thread:

   ```
   base  = n / workers        // số hàng tối thiểu mỗi thread nhận
   extra = n % workers        // số thread được nhận thêm 1 hàng
   thread t nhận base + (t < extra ? 1 : 0) hàng, bắt đầu ngay sau hàng cuối của thread t-1
   ```

   Ví dụ N = 65, 4 thread: 17, 16, 16, 16 hàng, tức `[0,17) [17,33) [33,49) [49,65)`. Thread cuối luôn kết thúc đúng ở `n`. Không có hàng nào bị bỏ sót hay bị hai thread cùng làm.
4. **`run_work()`**:
   - `workers == 1`: gọi thẳng `multiply_rows(p, 0, p->n)` như bản gốc. Đề cho phép thread chính tự tính trong trường hợp này.
   - `workers > 1`: tạo **đúng `workers` thread tính toán** bằng `pthread_create`; thread chính chỉ chờ chứ không tự nhân phần nào. Đề tính `THREADS` là số thread tính toán. Sau đó `pthread_join` **mọi** thread rồi mới `return 0`.
   - `main()` đã giới hạn `workers` trong khoảng 1–32 (`parse_size(argv[2], 1, 32, ...)`), nên mảng `pthread_t` và mảng struct cỡ 32 khai báo trong hàm là đủ.
5. **Kiểm mã trả về.** `pthread_create` trả số lỗi chứ không đặt `errno`. Nếu thread thứ k tạo hỏng: `join` các thread đã tạo, in lỗi ra `stderr` bằng `strerror(err)`, rồi `return -1`. Khi đó `main()` sẽ bỏ qua phần in kết quả và thoát với mã 1. `pthread_join` cũng kiểm như vậy.

Mỗi thread cần **struct riêng**, giữ sống tới khi `join`. Không dùng chung một biến rồi sửa trong vòng lặp: thread có thể chưa đọc kịp thì giá trị đã bị đổi.

### Tự kiểm (trong VM Ubuntu)

```bash
make clean && make                                   # không warning
for t in 1 2 3 4 5 8 16 32; do ./matmul 65 $t | grep checksum; done
# cả 8 dòng phải là checksum=09284bcb8d0d3932

./matmul 1 1 && ./matmul 7 7                         # N nhỏ, mỗi thread 1 hàng
./matmul 4 8; echo "rc=$?"                           # threads > N: main báo usage, rc=1
for t in 1 2 4 8; do ./matmul 1536 $t; done          # checksum=b93dafc2091a2325 cho cả 4
```

Ghi vào PR mục *How I tested* các lệnh trên kèm output thật. Ghi thêm số vCPU của VM lúc thử (`nproc`).

Nếu VM có từ 2 vCPU trở lên thì `cpu_s` của lần chạy 4 thread phải gần gấp mấy lần `elapsed_s`. Đó là dấu hiệu các thread thật sự chạy song song. Nếu `cpu_s ≈ elapsed_s` ở mọi số thread thì kiểm lại: có thể các thread đang chạy lần lượt (ví dụ `join` ngay trong vòng lặp `create`).

### Lỗi hay gặp

| Triệu chứng | Nguyên nhân |
|---|---|
| Checksum đúng với 65/1 nhưng sai với 65/3 | Chia hàng sai, thiếu hoặc trùng phần dư |
| Checksum lúc đúng lúc sai giữa các lần chạy | Các thread dùng chung một struct tham số |
| `elapsed_s` không giảm khi tăng thread dù VM có 4 vCPU | `pthread_join` nằm trong vòng lặp tạo thread |
| Warning `unused parameter` | Thiếu dùng `arg` hoặc thừa tham số; sửa code, không tắt cờ `-Wextra` |

## PR 2: đo máy B (branch `task1-may-b`)

Bắt đầu khi PR 1 của bạn và PR script của Hùng (`scripts/run_experiments.sh`) đều đã merge. Làm theo **mục "Đo" trong [`viec-2-trong-hung.md`](viec-2-trong-hung.md)**, chỉ khác:

- thư mục là `results/may-b/` thay cho `results/may-a/`;
- máy của bạn phải khác máy của Hùng (mục 2.7 của bản phân công). Trước khi đo, nhắn nhóm CPU và hệ điều hành của máy host để xác nhận;
- `docs/predictions.md` phải đã merge trước PR này.

## Trước buổi demo

Bạn là người trả lời chính câu *"nhóm chia việc thế nào"*. Phải giải thích được bằng lời, không nhìn code:

- vì sao các thread **không cần mutex**: mỗi thread chỉ ghi các hàng của mình trong C, còn A và B chỉ được đọc;
- vì sao bắt buộc `pthread_join` trước khi `main()` đọc đồng hồ kết thúc và tính checksum;
- điều gì xảy ra với 65 hàng và 4 thread.

Xong khi:

- `make` không warning; checksum 65 đúng với 1–32 thread; checksum 1536 đúng với 1, 2, 4, 8 thread;
- PR đo máy B đã merge, đủ 12 file trong `results/may-b/raw/` cùng `vm-config.md`.
