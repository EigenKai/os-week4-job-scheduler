# Pre-Measurement Predictions (Lab 4: CPU and Thread Performance)

**Workload:** `matmul` with `N = 1536` (checksum `b93dafc2091a2325`).  
**Baseline:** For each vCPU count `p`, speedup is `S(p, t) = T(p, 1) / T(p, t)`, where `T(p, t)` is the median `elapsed_s` over 3 runs.

---

## 1. Predicted Speedup Table (12 Configurations)

| VM vCPUs (`p`) | 1 thread | 2 threads | 4 threads | 8 threads |
|---|---|---|---|---|
| **1 vCPU** | `1.00` (baseline) | `0.95 – 1.00` | `0.90 – 1.00` | `0.85 – 1.00` |
| **2 vCPUs** | `1.00` (baseline) | `1.75 – 1.98` | `1.70 – 1.95` | `1.65 – 1.92` |
| **4 vCPUs** | `1.00` (baseline) | `1.75 – 1.98` | `3.20 – 3.85` | `3.00 – 3.75` |

---

## 2. Predictions for Discussion Questions (Q1–Q4)

### Q1 — 1 vCPU: 1 thread vs. 4 threads
With 1 vCPU, `elapsed_s` at 4 threads will be within **0% to +10% slower** than at 1 thread (speedup `0.90 – 1.00`). The 4 threads are **concurrent, not truly parallel**: a single vCPU can execute only one thread at any instant, so the OS scheduler must time-share the CPU among the 4 CPU-bound threads. Because `multiply_rows()` has no I/O or blocking synchronization, threads rarely yield voluntarily; therefore `involuntary_switches` will **increase substantially** (at least **2x–4x** higher than at 1 thread) due to timer-interrupt preemption, adding minor context-switch and cache-thrashing overhead.

### Q2 — 1 thread: 1 vCPU vs. 4 vCPUs
Increasing the VM from 1 vCPU to 4 vCPUs while running 1 thread will **not** make the program faster: `elapsed_s` at `(4 vCPU, 1 thread)` will stay within **±5%** of `(1 vCPU, 1 thread)`. A single-threaded process can occupy at most one core/vCPU at a time, leaving the other 3 vCPUs idle as far as `matmul` is concerned. By Amdahl's Law, the parallelizable fraction utilized by 1 thread is effectively zero across additional vCPUs, so extra vCPUs only reduce interference from background OS daemons rather than speeding up the matrix multiplication itself.

### Q3 — 2 and 4 threads on 2 and 4 vCPUs: Parallelism and `cpu_s` vs. `elapsed_s`
True parallelism occurs when multiple threads execute simultaneously on distinct vCPUs: `(2 vCPU, 2 threads)`, `(2 vCPU, 4 threads)` (2 at a time), `(4 vCPU, 2 threads)`, and `(4 vCPU, 4 threads)` (up to 4 at a time), with `(2 vCPU, 2 threads)` reaching `S ≈ 1.75–1.98` and `(4 vCPU, 4 threads)` reaching `S ≈ 3.20–3.85`. Because `clock_gettime(CLOCK_PROCESS_CPUTIME_ID, ...)` sums CPU time across **all** threads in the process, `cpu_s` will remain roughly equal to the 1-thread `elapsed_s` (within **±10%**, slightly higher at more threads due to thread management and cache misses). Consequently, when `t <= p` on an unloaded host, the ratio `cpu_s / elapsed_s` will be close to **`t`** (e.g., `~1.8–2.0` for `t = 2` on `p >= 2`, and `~3.4–4.0` for `t = 4` on `p = 4`), whereas on 1 vCPU `cpu_s / elapsed_s` stays `<= 1.0`.

### Q4 — 4 vCPUs: 4 threads vs. 8 threads
On a 4-vCPU VM, increasing from 4 threads to 8 threads will **not** improve `elapsed_s`; instead, `elapsed_s` will be **0% to 10% slower** than at 4 threads. Since there are only 4 vCPUs, at most 4 threads can run in parallel at any moment, so 8 CPU-bound threads oversubscribe the 4 vCPUs (2 runnable threads per vCPU on average). This forces the OS scheduler to preempt and time-slice threads across the 4 run queues, causing `involuntary_switches` to **increase noticeably** (at least **2x** higher than at 4 threads) and slightly degrading cache locality without adding compute capacity.

---

## 3. Two-Host Comparison Prediction (Machine A vs. Machine B)

*(Note: Host hardware details for Machine A and Machine B are recorded in `results/may-a/vm-config.md` and `results/may-b/vm-config.md` once measured.)*

1. **Single-thread speed (`elapsed_s` at `p = 1, t = 1`):** The host with higher single-core IPC / clock frequency and larger per-core L2/L3 cache (e.g., newer-generation x86-64 or Apple Silicon arm64) will achieve a **lower** 1-thread `elapsed_s` (faster by **>15%** if one host is a modern high-IPC CPU and the other is an older/lower-clock mobile CPU).
2. **4-vCPU speedup (`S(4, 4)`):** The host that has **at least 4 dedicated physical cores** (not relying on SMT/Hyper-Threading to supply 4 vCPUs) and lighter host background load will achieve a `S(4, 4)` closer to the ideal `4.00` (expected **`3.50 – 3.85`**), whereas a host with fewer physical cores, shared L3 bandwidth saturation, or higher hypervisor scheduling contention will show a lower `S(4, 4)` (expected **`2.80 – 3.40`**) and higher variance across the 3 runs.
