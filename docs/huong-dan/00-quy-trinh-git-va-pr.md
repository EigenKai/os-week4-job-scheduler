# Quy trình git và pull request cho cả nhóm

Ai cũng đọc file này trước, rồi mới đọc file hướng dẫn của việc mình:

| Việc | Người làm | File hướng dẫn |
|---|---|---|
| 1 | Hoàng Phi Long (`longquawns`) | [`viec-1-phi-long.md`](viec-1-phi-long.md) |
| 2 | Lưu Trọng Hùng (`Hungluu1702`) | [`viec-2-trong-hung.md`](viec-2-trong-hung.md) |
| 3 | Hoàng Đình Vĩnh Khang (`ggg-maker-pixel`) | [`viec-3-vinh-khang.md`](viec-3-vinh-khang.md) |
| 4 | Huỳnh Lương Anh Tú (`AnhTu97ccmk`) | [`viec-4-anh-tu.md`](viec-4-anh-tu.md) |
| 5 | Phạm Tuấn Anh (`EigenKai`) | review, merge, thí nghiệm, báo cáo |

Giao ước kỹ thuật (kiểu dữ liệu, chữ ký hàm, mô hình thời gian, định dạng log) nằm ở **mục 2 của [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md)**. File hướng dẫn chỉ nói *làm theo thứ tự nào*; chỗ nào hai file nói khác nhau thì mục 2 đúng.

## 1. Chuẩn bị một lần

1. **Nhận lời mời vào repo.** Mở email từ GitHub hoặc vào https://github.com/EigenKai/os-week4-job-scheduler/invitations rồi bấm *Accept*. Chưa accept thì push sẽ báo `403` / `Permission denied`. Lời mời hết hạn sau 7 ngày.
2. **Môi trường.** Code dùng `pthread` và `clock_gettime`, nên chạy trên Linux: VM Ubuntu 24.04 của lab, hoặc WSL Ubuntu trên Windows. macOS cũng biên dịch được. Cần `gcc`, `make`, `git`, `python3`:

   ```bash
   sudo apt update && sudo apt install -y build-essential git python3
   ```

3. **Khai tên cho git** (dùng đúng email gắn với tài khoản GitHub để commit hiện tên bạn):

   ```bash
   git config --global user.name  "Tên Của Bạn"
   git config --global user.email "email-github-cua-ban@example.com"
   ```

4. **Cài `gh` và đăng nhập** (không bắt buộc, nhưng mở PR nhanh hơn): `sudo apt install -y gh`, rồi `gh auth login` → GitHub.com → HTTPS → Login with a web browser.
5. **Clone ra ngoài Google Drive / OneDrive** (Drive rải tệp `Icon` vào `.git` và làm hỏng repo):

   ```bash
   mkdir -p ~/Projects && cd ~/Projects
   git clone https://github.com/EigenKai/os-week4-job-scheduler.git
   cd os-week4-job-scheduler
   ```

## 2. Vòng làm việc cho MỖI PR

Một PR = một phần việc nhỏ, xem được trong 10–15 phút. Mỗi file hướng dẫn đã chia sẵn việc của bạn thành vài PR kèm tên branch.

### Bước 1: cắt branch mới từ `main` mới nhất

```bash
git switch main
git pull
git switch -c task<N>-<chu-de>        # ví dụ: task3-policies
```

Tên branch: `task<N>-<chủ-đề>`, chữ thường, nối bằng gạch ngang, không dấu. `<N>` là số việc của bạn.

### Bước 2: code, build, tự kiểm

```bash
make clean && make          # phải KHÔNG có dòng warning nào
```

Cộng các phép kiểm riêng ghi trong file hướng dẫn của bạn.

### Bước 3: commit

```bash
git status                  # xem đúng là chỉ file của mình bị đổi
git add src/scheduler.c     # add TỪNG file, đừng `git add .` mù
git commit -m "feat: add SJF and priority comparators"
```

Message theo dạng `<loại>: <mô tả ngắn bằng tiếng Anh>`; loại là `feat` (thêm chức năng), `fix` (sửa lỗi), `test`, `docs`, `chore` (Makefile, cấu hình). Commit nhiều lần cũng được.

**Không bao giờ commit** file build ra: `scheduler`, `scheduler_tsan`, `tests/test_scheduler`, `*.o`. `.gitignore` đã chặn sẵn; nếu `git status` vẫn hiện chúng thì đừng add.

### Bước 4: push và mở PR

```bash
git push -u origin HEAD
gh pr create --base main --reviewer EigenKai \
  --title "feat: add scheduling policies" \
  --body "Task: 3 – Scheduling policies
Files changed: src/scheduler.c
How I tested: make clean && make (no warnings); make test -> 12/12 passed
Open questions: none"
```

Không có `gh` thì: sau `git push`, terminal in một link `https://github.com/EigenKai/os-week4-job-scheduler/pull/new/<branch>`. Mở link → chọn base `main` → điền tiêu đề và nội dung theo đúng 4 dòng mẫu trên → bên phải chọn **Reviewers → EigenKai** → *Create pull request*.

Phần **How I tested** phải là lệnh thật bạn đã chạy và kết quả thật nó in ra. Không chạy thì ghi "chưa chạy", đừng đoán.

### Bước 5: chờ review, DỪNG ở đó

- **Không tự merge**, không approve, không bật auto-merge, không nhờ người khác merge. GitHub cũng chặn: chỉ `EigenKai` merge được.
- Tuấn Anh yêu cầu sửa thì sửa trên **cùng branch** rồi push lại; PR tự cập nhật, không mở PR mới:

  ```bash
  git add <file> && git commit -m "fix: address review comments"
  git push
  ```

- Sau khi PR được merge: quay về bước 1 cho PR kế tiếp (`git switch main && git pull && git switch -c ...`). Branch cũ xoá được: `git branch -d <tên-branch-cũ>`.

## 3. Khi `main` đã thay đổi trong lúc bạn đang làm

Người khác được merge trước bạn là chuyện bình thường. Kéo phần mới về branch của mình bằng **merge** (không dùng rebase, vì rebase xong phải force-push mà repo cấm force-push):

```bash
git switch main && git pull
git switch task<N>-<chu-de>
git merge main
```

Nếu báo `CONFLICT`: mở file bị liệt kê, tìm các khối `<<<<<<<` … `=======` … `>>>>>>>`, giữ phần đúng, xoá ba dòng đánh dấu, rồi:

```bash
git add <file> && git commit      # message mặc định "Merge branch 'main'" là được
make clean && make
git push
```

Conflict nằm trong file **không phải của bạn** thì đừng tự chọn; nhắn Tuấn Anh.

## 4. Luật chung

- **Chỉ sửa file mình sở hữu** (bảng trong `README.md` và trong file hướng dẫn của bạn). Cần đổi file người khác thì ghi vào phần *Open questions* của PR hoặc nhắn nhóm. Ngoại lệ duy nhất: PR đầu tiên của Việc 1 tạo bản tạm (stub) cho mọi file `.c`.
- **Không đổi giao ước ở mục 2** (chữ ký hàm, kiểu dữ liệu, định dạng log, luật hoà) trong code. Muốn đổi thì mở PR sửa `docs/phan-cong-5-dau-viec.md` trước.
- **Không bịa số đo.** Mọi con số trong PR, `results/` và báo cáo phải từ lần chạy thật.
- **Không force-push** (`git push -f`), không xoá branch của người khác, không viết lại lịch sử `main`.
- Trước khi mở PR: `make clean && make` không warning; khi `scripts/check.sh` đã có thì nó không được in `FAIL`.
- Dùng AI (Claude Code, Copilot, Cursor, Gemini, Codex...) cũng được, nhưng nó phải theo `AGENTS.md`; đừng để nó tự commit lên `main` hay tự merge. Code AI viết thì bạn vẫn phải hiểu từng dòng, vì đề yêu cầu ai cũng giải thích được hệ thống.

## 5. Lỗi hay gặp

| Thông báo | Nguyên nhân | Cách xử lý |
|---|---|---|
| `remote: Permission to ... denied` / `403` | Chưa accept lời mời | Làm bước 1 của mục 1 |
| `protected branch hook declined` / `Changes must be made through a pull request` | Bạn đang push lên `main` | `git switch -c task<N>-...` rồi push branch đó; commit đã lỡ làm trên `main` vẫn đi theo sang branch mới. Sau đó đưa `main` local về như remote: `git switch main && git reset --hard origin/main` (chỉ làm khi đã chắc commit nằm trong branch mới) |
| `Updates were rejected because the remote contains work...` | Branch trên GitHub có commit mà máy bạn chưa có | `git pull` rồi `git push` |
| `undefined reference to ...` khi `make` | Hàm chưa có trong stub, hoặc sai chữ ký so với `common.h` | So lại với mục 2.3 |
| `fatal: not a git repository` | Đang đứng sai thư mục | `cd ~/Projects/os-week4-job-scheduler` |

## 6. Đoạn báo cáo của mỗi người

Ngoài code, mỗi người viết **nửa trang tới một trang tiếng Anh** về phần mình, nộp bằng một PR riêng thêm file `docs/report/task<N>-<chủ-đề>.md` (ví dụ `docs/report/task3-policies.md`). Nội dung cần có ghi ở cuối file hướng dẫn của từng việc. Tuấn Anh ghép các đoạn này vào báo cáo LaTeX. Trước khi viết, đọc hết `src/` để hiểu cả hệ thống, không chỉ phần mình.
