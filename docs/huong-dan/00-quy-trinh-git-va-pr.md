# Quy trình git và pull request cho cả nhóm

**Đề đã đổi (30/11/2026):** nhóm không làm *Job Scheduler* nữa, mà làm **Lab 4 — CPU and Thread Performance**. Ai đã clone repo thì chạy `git switch main && git pull` để lấy nội dung mới. Branch cũ của đề cũ (nếu còn ở máy) thì xoá được: `git branch -D <tên>`.

Mọi người đọc file này trước, sau đó đọc [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md), rồi mới đọc file hướng dẫn của việc mình:

| Việc | Người làm | File hướng dẫn |
|---|---|---|
| 1 | Hoàng Phi Long (`longquawns`) | [`viec-1-phi-long.md`](viec-1-phi-long.md) |
| 2 | Lưu Trọng Hùng (`Hungluu1702`) | [`viec-2-trong-hung.md`](viec-2-trong-hung.md) |
| 3 | Hoàng Đình Vĩnh Khang (`ggg-maker-pixel`) | [`viec-3-vinh-khang.md`](viec-3-vinh-khang.md) |
| 4 | Huỳnh Lương Anh Tú (`AnhTu97ccmk`) | [`viec-4-anh-tu.md`](viec-4-anh-tu.md) |
| 5 | Phạm Tuấn Anh (`EigenKai`) | review, merge, báo cáo LaTeX, demo |

Giao ước chung (phần không được sửa, checksum, tên file, cách tính trung vị và speedup) nằm ở **mục 2 của bản phân công**. File hướng dẫn chỉ nói *làm theo thứ tự nào*. Hai file nói khác nhau thì mục 2 đúng; mục 2 nói khác đề thì đề đúng.

## 1. Chuẩn bị (làm một lần)

1. **Nhận lời mời vào repo** (ai đã nhận rồi thì bỏ qua). Mở email từ GitHub hoặc vào https://github.com/EigenKai/os-week4-job-scheduler/invitations rồi bấm *Accept*. Chưa accept thì push sẽ báo `403` / `Permission denied`.
2. **Chuẩn bị VM Ubuntu.** Đề bắt chạy trong VM vì phải đổi số vCPU. Chương trình **không biên dịch được trên macOS**, và WSL không đổi được số vCPU theo cách đề yêu cầu. Trong VM cài:

   ```bash
   sudo apt update && sudo apt install -y build-essential git python3 python3-matplotlib
   ```

3. **Khai tên cho git.** Dùng đúng email gắn với tài khoản GitHub để commit hiện tên bạn:

   ```bash
   git config --global user.name  "Tên Của Bạn"
   git config --global user.email "email-github-cua-ban@example.com"
   ```

4. **Cài `gh` và đăng nhập** (không bắt buộc, nhưng mở PR nhanh hơn): `sudo apt install -y gh`, rồi `gh auth login` → GitHub.com → HTTPS → Login with a web browser.
5. **Clone repo ra ngoài Google Drive / OneDrive** (Drive rải tệp `Icon` vào `.git` và làm hỏng repo):

   ```bash
   mkdir -p ~/Projects && cd ~/Projects
   git clone https://github.com/EigenKai/os-week4-job-scheduler.git
   cd os-week4-job-scheduler
   make && ./matmul 65 1      # phải in checksum=09284bcb8d0d3932
   ```

## 2. Vòng làm việc cho MỖI PR

Một PR là một phần việc nhỏ, đọc hết được trong 10 phút. File hướng dẫn của mỗi người đã chia sẵn thành vài PR, kèm tên branch.

### Bước 1: tạo branch mới từ `main` mới nhất

```bash
git switch main
git pull
git switch -c task<N>-<chu-de>        # ví dụ: task1-pthreads
```

Tên branch theo dạng `task<N>-<chủ-đề>`: chữ thường, nối bằng gạch ngang, không dấu. `<N>` là số thứ tự việc của bạn.

### Bước 2: code và tự kiểm

```bash
make clean && make          # không được có dòng warning nào
./matmul 65 1 | grep checksum
```

Sau đó làm thêm các phép kiểm riêng ghi trong file hướng dẫn của bạn.

### Bước 3: commit

```bash
git status                  # kiểm tra đúng là chỉ có file của mình bị đổi
git add matmul.c            # add TỪNG file, đừng `git add .` mù
git commit -m "feat: split matrix rows across pthreads"
```

Message theo dạng `<loại>: <mô tả ngắn bằng tiếng Anh>`. Loại là `feat` (thêm chức năng), `fix` (sửa lỗi), `docs`, `test`, `chore` (script, cấu hình), hoặc `data` (số đo thật). Commit nhiều lần trên branch cũng được.

**Không bao giờ commit** file chạy `matmul`. `.gitignore` đã chặn sẵn; nếu `git status` vẫn hiện nó thì đừng add.

### Bước 4: push và mở PR

```bash
git push -u origin HEAD
gh pr create --base main --reviewer EigenKai \
  --title "feat: split matrix rows across pthreads" \
  --body "Task: 1 – run_work with pthreads
Files changed: matmul.c
How I tested: make clean && make (no warnings); ./matmul 65 4 -> checksum=09284bcb8d0d3932
Open questions: none"
```

Không có `gh` thì: sau `git push`, terminal in ra một link `https://github.com/EigenKai/os-week4-job-scheduler/pull/new/<branch>`. Mở link → chọn base `main` → điền tiêu đề và nội dung theo đúng 4 dòng mẫu ở trên → bên phải chọn **Reviewers → EigenKai** → *Create pull request*.

Phần **How I tested** phải là lệnh bạn đã chạy thật và kết quả thật nó in ra. Chưa chạy thì ghi "chưa chạy", đừng đoán.

### Bước 5: chờ review, DỪNG ở đó

- **Không tự merge**, không tự approve, không bật auto-merge, không nhờ người khác merge. GitHub cũng chặn sẵn: chỉ `EigenKai` merge được.
- Tuấn Anh yêu cầu sửa thì sửa trên **cùng branch** rồi push lại. PR tự cập nhật, không mở PR mới:

  ```bash
  git add <file> && git commit -m "fix: address review comments"
  git push
  ```

- Sau khi PR được merge, quay lại bước 1 cho PR tiếp theo. Branch cũ xoá được bằng `git branch -d <tên-branch-cũ>`.

## 3. Khi `main` thay đổi trong lúc bạn đang làm

Người khác được merge trước bạn là chuyện bình thường. Kéo phần mới về branch của mình bằng **merge**, không dùng rebase (rebase xong phải force-push, mà repo cấm force-push):

```bash
git switch main && git pull
git switch task<N>-<chu-de>
git merge main
```

Nếu báo `CONFLICT`: mở file bị liệt kê, tìm các khối `<<<<<<<` … `=======` … `>>>>>>>`, giữ phần đúng, xoá ba dòng đánh dấu, rồi:

```bash
git add <file> && git commit      # dùng message mặc định "Merge branch 'main'" là được
make clean && make
git push
```

Nếu conflict nằm trong file **không phải của bạn** thì đừng tự chọn; nhắn Tuấn Anh.

## 4. Luật chung

- **Chỉ sửa file mình sở hữu** (bảng ở mục 3 của bản phân công). Cần đổi file của người khác thì ghi vào phần *Open questions* của PR hoặc nhắn nhóm.
- **Không sửa phần đề cấm sửa** (mục 2.1 của bản phân công): phần sinh ma trận, `multiply_rows()`, checksum, phần đo thời gian, `Makefile`.
- **Không bịa số đo.** Mọi con số trong PR, trong `results/`, trong phần thảo luận và báo cáo phải từ lần chạy thật.
- **Không force-push** (`git push -f`), không xoá branch của người khác, không viết lại lịch sử `main`.
- Dùng AI (Claude Code, Copilot, Cursor, Gemini, Codex...) cũng được, nhưng phải để nó theo `AGENTS.md`: không tự commit lên `main`, không tự merge. Code do AI viết thì bạn vẫn phải hiểu từng dòng, vì **40/100 điểm là hỏi riêng từng người** về code và về hệ điều hành.

## 5. Lỗi hay gặp

| Thông báo | Nguyên nhân | Cách xử lý |
|---|---|---|
| `remote: Permission to ... denied` / `403` | Chưa accept lời mời | Làm bước 1 của mục 1 |
| `protected branch hook declined` / `Changes must be made through a pull request` | Bạn đang push lên `main` | `git switch -c task<N>-...` rồi push branch đó; commit đã lỡ làm trên `main` vẫn đi theo sang branch mới. Sau đó đưa `main` ở máy về giống remote: `git switch main && git reset --hard origin/main` (chỉ làm khi đã chắc commit nằm trong branch mới) |
| `Updates were rejected because the remote contains work...` | Branch trên GitHub có commit mà máy bạn chưa có | `git pull` rồi `git push` |
| `no member named 'ru_nvcsw' in 'struct rusage'` | Đang biên dịch trên macOS | Biên dịch trong VM Ubuntu |
| `Multi-threaded execution is not implemented yet.` | Việc 1 chưa merge, hoặc bạn chưa `git pull` | `git switch main && git pull && make` |
| `fatal: not a git repository` | Đang đứng sai thư mục | `cd ~/Projects/os-week4-job-scheduler` |

## 6. Không có báo cáo riêng từng người

Đề mới không cần báo cáo dài (*"The group does not need to prepare a separate long report"*). Nhóm nộp code, bảng số đo, biểu đồ và câu trả lời ngắn. Bù lại, mỗi người phải tự trả lời được mọi câu ở mục 4 của bản phân công, vì buổi demo hỏi riêng từng người.
