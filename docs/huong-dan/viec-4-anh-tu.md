# Việc 4 (Huỳnh Lương Anh Tú): dự đoán và trả lời thảo luận

Đọc trước: [`00-quy-trinh-git-va-pr.md`](00-quy-trinh-git-va-pr.md), [`../phan-cong-5-dau-viec.md`](../phan-cong-5-dau-viec.md), và **mục 6 của đề** (*Discussion and presentation*).

File bạn sở hữu: `docs/predictions.md`, `docs/discussion.md`. Cả hai viết bằng **tiếng Anh**, giống ngôn ngữ của đề. Phần thảo luận nhóm chiếm 20 điểm, chấm theo tiêu chí *"Predictions and explanations supported by results"*.

Ôn trước: slide chương 4 (Threads: concurrency vs. parallelism, Amdahl), chương 5 (CPU Scheduling: time-sharing, preemption, context switch, dispatcher).

## PR 1: dự đoán (branch `task4-predictions`, làm NGAY)

PR này **phải merge trước mọi PR số đo**. Đề bắt nhóm dự đoán trước khi đo, và PR số đo của Hùng và Long phải chờ PR này. Viết khi chưa thấy số đo, kể cả số đo thử của người khác.

`docs/predictions.md`, khoảng một trang:

1. **Bảng dự đoán speedup** cho 12 cấu hình (1, 2, 4 vCPU × 1, 2, 4, 8 thread). Ghi khoảng ước lượng, ví dụ "≈ 1.0" hoặc "1.7–2.0", không cần chính xác.
2. **Dự đoán cho từng câu trong 4 câu của đề**, mỗi câu 2–4 câu trả lời, kèm lý do bằng khái niệm HĐH:
   - Q1: 1 vCPU, tăng từ 1 lên 4 thread → thời gian thay đổi thế nào? 4 thread có chạy *đồng thời thật* không? `involuntary_switches` sẽ thế nào?
   - Q2: 1 thread, VM tăng từ 1 lên 4 vCPU → nhanh hơn không? Vì sao?
   - Q3: 2 và 4 thread trên VM 2 và 4 vCPU → cấu hình nào song song thật? `cpu_s` so với `elapsed_s` sẽ ra sao?
   - Q4: VM 4 vCPU, 4 thread so với 8 thread → thêm thread có nhanh hơn không? context switch thay đổi thế nào?
3. **Dự đoán hai máy:** máy nào nhanh hơn ở 1 thread, máy nào có speedup gần lý tưởng hơn ở 4 vCPU, và vì sao. Hỏi Hùng và Long cấu hình máy host trước khi viết.

Mỗi dự đoán viết thành một câu có thể kiểm tra được bằng số, ví dụ: *"With 1 vCPU, elapsed time with 4 threads will be within 10% of the 1-thread time"*. Tránh câu kiểu "performance may change".

PR này dễ, nên **mở sớm**; mở muộn là cả nhóm phải chờ.

## PR 2: trả lời thảo luận (branch `task4-discussion`)

Bắt đầu khi PR 3 của Khang (`results.csv` và biểu đồ) đã merge. `docs/discussion.md`, đúng như đề nói là *"a short set of answers"*, tối đa khoảng 2 trang.

Với **mỗi câu Q1–Q4**, viết theo bốn ý:

1. **Measured:** dẫn số thật từ `results/may-a/results.csv` và `results/may-b/results.csv` (thời gian trung vị, speedup, `cpu_s`, context switch). Ghi rõ số đó của máy nào.
2. **Prediction check:** dự đoán đúng hay sai, và lệch bao nhiêu.
3. **Explanation:** giải thích bằng khái niệm HĐH: time-sharing, preemption, run queue, scheduler đặt thread lên vCPU nào, context switch, `cpu_s` cộng dồn thời gian của mọi thread.
4. **What the data does not prove:** tách rõ điều số đo chứng minh với điều chỉ là giả thuyết. Đề nhắc hai điều:
   - *"Context-switch counts alone are not proof of the cause of a performance difference."*
   - *"A guest vCPU is not necessarily a dedicated physical core."*

Thêm mục **Q5 — Two hosts**: hai máy khác nhau chỗ nào trong số đo (tốc độ 1 thread, speedup ở 4 vCPU, số context switch). Đưa ra giải thích có thể (kiến trúc CPU, số nhân thật, phần mềm ảo hoá, tác vụ khác trên host), và nói rõ cái nào **chưa kiểm chứng**.

Không chép số bằng tay từ ảnh biểu đồ; lấy số từ file CSV. Nếu thấy số lạ (ví dụ một lần chạy chậm hẳn), hỏi người đo máy đó trước khi viết, đừng tự bỏ số.

## Trước buổi demo

Bạn trả lời chính phần thảo luận, nhưng **mọi người** đều phải trả lời được 4 câu, vì 40 điểm là hỏi từng người. Sau khi PR 2 merge, đọc qua cùng cả nhóm một lần. Chuẩn bị sẵn câu "đoán trước" cho phần demo, ví dụ: *"Bây giờ VM có 2 vCPU, chạy 8 thread; nhóm đoán thời gian gần bằng lúc 2 thread vì …"*.

Xong khi `docs/predictions.md` đã merge trước mọi PR số đo, và `docs/discussion.md` trả lời đủ Q1–Q5 bằng số thật.
