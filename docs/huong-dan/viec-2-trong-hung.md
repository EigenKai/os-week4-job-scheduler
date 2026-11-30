# Việc 2 (Lưu Trọng Hùng): script đo, dựng VM, đo máy A

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md), mục 2 của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md), và mục 4–5 của đề (*Understanding the output*, *Experiments*).

File bạn sở hữu: `scripts/run_experiments.sh`, `results/may-a/`.

Số đo chiếm 15 điểm, và đề chấm *"consistent workload, VM configuration and measurements"*. Phần của bạn quyết định số đo có đáng tin hay không.

## PR 1: script đo (branch `task2-run-script`, bắt đầu ngay)

```bash
git switch main && git pull && git switch -c task2-run-script
```

`scripts/run_experiments.sh`, chạy bằng bash, cách dùng:

```bash
scripts/run_experiments.sh <may-a|may-b> [N]     # N mặc định 1536
```

Script làm theo đúng thứ tự sau:

1. `set -euo pipefail` (thiếu `pipefail` thì `./matmul` lỗi trong vòng lặp nối qua `tee` vẫn không làm script dừng), rồi `cd` về gốc repo (`cd "$(dirname "$0")/.."`).
2. Kiểm tham số: tên máy chỉ được là `may-a`, `may-b`, hoặc `thu` (thư mục để chạy thử, `.gitignore` đã chặn); sai thì in cách dùng ra `stderr` và `exit 1`.
3. `p=$(nproc)`. Nếu `p` không phải 1, 2 hoặc 4 thì báo lỗi và thoát: đề chỉ dùng ba mức này.
4. `make` (đề cấm sửa `Makefile`, chỉ gọi nó).
5. Nếu `results/<may>/raw/cpu${p}_thr1.txt` đã tồn tại thì **dừng**, không ghi đè. Muốn đo lại thì người đo tự xoá file cũ và ghi lý do (mục 2.8 của bản phân công).
6. `mkdir -p "results/$may/raw"`, rồi lưu `lscpu` vào `results/<may>/raw/lscpu_cpu${p}.txt`.
7. Với `t` lần lượt 1, 2, 4, 8, chạy đúng lệnh mẫu của đề:

   ```bash
   for r in 1 2 3; do ./matmul "$N" "$t"; done | tee "results/$may/raw/cpu${p}_thr${t}.txt"
   ```

8. Sau mỗi file, kiểm tra: đúng 21 dòng, và cả 3 dòng `checksum=` giống nhau. Sai thì báo lỗi và thoát với mã khác 0.

Không thêm vòng khởi động (warm-up), không bỏ lần chạy nào, không tự tính trung vị trong script. Trung vị là việc của Việc 3.

Thử khi Việc 1 chưa merge: chương trình gốc chỉ nhận 1 thread, nên script sẽ dừng ở `t = 2` với lỗi `Multi-threaded execution is not implemented yet.` Như vậy là đúng. Luôn thử bằng `scripts/run_experiments.sh thu`, không thử bằng `may-a` / `may-b`; `results/thu/` không bao giờ bị commit. Thử thêm: chạy lần hai khi `results/thu/raw/cpu<p>_thr1.txt` đã có thì script phải từ chối ghi đè. Ghi output thật vào *How I tested*.

## Dựng VM cho máy A

- Máy host của bạn phải cấp được **4 vCPU** cho VM. Không đủ thì báo nhóm ngay (mục 2.7 của bản phân công).
- Nhắn nhóm CPU, số nhân và hệ điều hành của máy bạn. Long sẽ chọn máy B khác máy bạn.
- Chỉ dùng **một VM duy nhất** trong suốt thí nghiệm. RAM để cố định (ví dụ 4 GB); chỉ được đổi số vCPU.
- Đổi số vCPU: tắt hẳn VM (Shut down, không Suspend) → VirtualBox: *Settings → System → Processor*; VMware: *Settings → Processors & Memory* → bật lại → `nproc` và `lscpu` phải ra đúng số mới.

## PR 2: đo máy A (branch `task2-may-a`)

Bắt đầu khi **cả hai** PR sau đã merge: `run_work()` của Long, và `docs/predictions.md` của Anh Tú. Đề bắt dự đoán trước khi đo.

### Đo

Làm ba lượt, lần lượt với VM 1, 2 rồi 4 vCPU:

```bash
# sau khi đổi vCPU và bật VM:
nproc                                  # kiểm số vCPU
cd ~/Projects/os-week4-job-scheduler
git switch task2-may-a                 # lượt đầu: git switch main && git pull && git switch -c task2-may-a
make clean && make
./matmul 65 4 | grep checksum          # 09284bcb8d0d3932
scripts/run_experiments.sh may-a
```

Trong lúc đo:

- Đóng mọi ứng dụng không cần thiết trên máy host (trình duyệt, game, đồng bộ Drive) và trong VM. Để máy cắm sạc.
- Không dùng máy trong lúc script chạy. Mỗi lượt mất dưới 1 phút với N = 1536.
- Lượt 1 vCPU: nếu `elapsed_s` của 1 thread dưới khoảng 0,5 s thì **dừng**, báo nhóm để chốt N lớn hơn theo mục 2.3. Không tự đổi N.

### `results/may-a/vm-config.md`

Ghi bằng tay:

- máy host: hãng và tên CPU, số nhân/luồng thật, RAM, hệ điều hành host;
- phần mềm ảo hoá và phiên bản; bản Ubuntu trong VM; RAM của VM;
- N đã dùng;
- ngày giờ của từng lượt đo; những gì đã đóng trên máy host;
- có đo lại cấu hình nào không, và vì sao.

Output `lscpu` đã nằm trong `raw/lscpu_cpu<p>.txt`, không cần chép lại.

### Commit

```bash
git add results/may-a/raw results/may-a/vm-config.md
git commit -m "data: measurements on machine A (1, 2, 4 vCPUs)"
```

Kiểm tra trước khi mở PR: `ls results/may-a/raw` phải có đúng 12 file `cpu*_thr*.txt` cùng 3 file `lscpu_cpu*.txt`.

## Trước buổi demo

Bạn là người chuẩn bị VM để demo và trả lời chính câu *"nhóm đo thế nào"*. Phải giải thích được:

- `nproc` (số vCPU Linux thấy) và tham số thread của chương trình là **hai đại lượng độc lập**;
- vì sao chạy 3 lần và lấy trung vị;
- vì sao phải giữ nguyên RAM, N và máy host khi chỉ muốn xem tác dụng của số vCPU.

Xong khi PR script và PR đo máy A đã merge, đủ 12 file số đo và `vm-config.md`.
