# Machine A (Lưu Trọng Hùng): VM configuration

## Host
- CPU: 11th Gen Intel Core i5-11320H @ 3.20 GHz, 4 cores / 8 logical processors
- RAM: 24 GB (23.7 GB usable)
- OS: Windows 11 Home, version 24H2
- Virtualization: VMware Workstation 17.6.2

## VM
- Guest: Ubuntu 24.04.5 LTS
- VM RAM: 19 GiB total as reported by `free -h`, unchanged in all rounds
- Only the vCPU count changed (1, 2, 4). The VM was powered off (not suspended) before each change; nproc and lscpu were checked after each boot (lscpu saved in raw/lscpu_cpu<p>.txt).

## Experiment
- N = 1536, command: scripts/run_experiments.sh may-a
- Laptop on charger; other host applications closed before measuring.

| Round | vCPUs | nproc after boot | Started at (30/11/2026) | Kept |
|---|---|---|---|---|
| 1 | 2 | 2 | about 16:30 | yes |
| 2 | 1 | 1 | 16:56 | no, see Notes |
| 3 | 4 | 4 | 17:00 | yes |
| 4 | 1 | 1 | 17:24 | no, see Notes |
| 5 | 1 | 1 | 17:28 (uptime 6 min, load average 0.21) | yes |

## Notes: re-measurement of the 1-vCPU round
- First attempt (16:56, started right after boot): 1 thread elapsed_s 8.68 / 7.19 / 4.30 s while cpu_s was only 2.37 / 2.42 / 2.18 s, and elapsed kept decreasing through the round. The single vCPU was not getting full CPU time (boot-time services in the guest and/or the host). This gave an impossible speedup of about 3 on one vCPU, so the whole round was discarded (review F2).
- Second attempt (17:24): started too early, 1 minute after boot with load average 4.73 instead of < 0.2. 1 thread elapsed_s 4.45 / 3.56 / 3.46 s vs cpu_s 2.46 / 2.76 / 2.77 s, so still disturbed. Discarded for not meeting the precondition.
- Kept attempt (17:28): waited until the 1-minute load average was about 0.2, then ran the script once and kept the result. elapsed_s is close to cpu_s for every thread count (medians 2.815 / 3.146 / 3.067 / 3.086 s for 1 / 2 / 4 / 8 threads).
- The 2-vCPU and 4-vCPU rounds were not re-measured.
- 4 vCPUs, 1 thread: the first run (3.58 s) was slower than the next two (2.56, 2.62 s); kept as measured.