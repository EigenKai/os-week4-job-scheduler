# Cấu hình máy B và nhật ký đo (`may-b`)

## 1. Cấu hình máy host

- **CPU:** 13th Gen Intel(R) Core(TM) i7-13620H (10 nhân / 16 luồng)
- **RAM:** 16 GB
- **Hệ điều hành host:** Windows 11 Home Single Language (Build 26200)

## 2. Cấu hình phần mềm ảo hoá và máy ảo (VM)

- **Phần mềm ảo hoá:** VMware Workstation 26.0.1 (build-25688693)
- **Hệ điều hành trong VM (Guest OS):** Ubuntu 24.04.5 LTS (`x86_64`)
- **RAM cấp cho VM:** 6 GB (cố định trong cả 3 lượt đo; `5.7Gi` khả dụng trong `free -h`)
- **Các mức vCPU đã đo:** `1`, `2`, `4` (kiểm tra `nproc` và `lscpu` sau mỗi lần tắt hẳn VM, đổi cấu hình vCPU và khởi động lại; output chi tiết lưu tại `raw/lscpu_cpu1.txt`, `raw/lscpu_cpu2.txt`, `raw/lscpu_cpu4.txt`)
- **Kích thước ma trận (`N`):** `1536` (checksum chuẩn `b93dafc2091a2325`)

## 3. Nhật ký 3 lượt đo (ngày 30/11/2026, giờ địa phương `+0700`)

Thứ tự đo thực tế theo timestamp các file trong `results/may-b/raw/`:

| Thứ tự | Cấu hình VM | Thời gian đo (`+0700`) | Các file sinh ra |
|---|---|---|---|
| Lượt 1 | `2 vCPU` (`nproc = 2`) | `2026-11-30 16:48:21` – `16:48:28` | `lscpu_cpu2.txt`, `cpu2_thr{1,2,4,8}.txt` |
| Lượt 2 | `1 vCPU` (`nproc = 1`, bản đo lại) | `2026-11-30 16:53:21` – `16:53:37` | `lscpu_cpu1.txt`, `cpu1_thr{1,2,4,8}.txt` |
| Lượt 3 | `4 vCPU` (`nproc = 4`) | `2026-11-30 16:55:32` – `16:55:38` | `lscpu_cpu4.txt`, `cpu4_thr{1,2,4,8}.txt` |

## 4. Môi trường khi đo

- Laptop cắm sạc trong suốt quá trình đo.
- Trên máy host Windows 11: đã đóng toàn bộ các tab và ứng dụng đang mở khác, chỉ giữ VMware Workstation chạy máy ảo Ubuntu.

## 5. Ghi chú đo lại

- **Có đo lại toàn bộ lượt `1 vCPU` (`cpu1_*`):** Lượt đo `1 vCPU` đầu tiên được chạy ngay sau khi boot VM nên các tiến trình nền lúc khởi động của Ubuntu chiếm CPU, làm `elapsed_s` ở `threads=1` tăng bất thường (`4.37–6.94s`, `involuntary_switches` từ `1021` đến `1861`).
- Sau khi xoá toàn bộ bộ file `cpu1_*` của lượt lỗi đó, chờ hệ thống ổn định (kiểm tra bằng `vmstat 1 3`) rồi chạy lại `./scripts/run_experiments.sh may-b` cho cả 4 mức `1, 2, 4, 8` thread thì kết quả ổn định và sạch (`elapsed_s` nằm trong khoảng `1.11–1.63s`, cụ thể `threads=1` đạt `1.16–1.63s`).
