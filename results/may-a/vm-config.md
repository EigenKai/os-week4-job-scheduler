# Machine A (Lưu Trọng Hùng): VM configuration

## Host
- CPU: 11th Gen Intel Core i5-11320H @ 3.20 GHz, 4 cores / 8 logical processors
- RAM: 24 GB (23.7 GB usable)
- OS: Windows 11 ...                      <!-- Settings → System → About, e.g. Home 23H2 -->
- Virtualization: VMware Workstation ...  <!-- Help → About VMware Workstation -->

## VM
- Guest: ...                              <!-- lsb_release -d, e.g. Ubuntu 24.04.1 LTS -->
- VM RAM: ... GB, unchanged in all rounds <!-- from MemTotal -->
- Only the vCPU count changed (1, 2, 4). The VM was powered off (not suspended) before each change, and nproc / lscpu were checked after each boot (saved in raw/lscpu_cpu<p>.txt).

## Experiment
- N = 1536, command: scripts/run_experiments.sh may-a
- Laptop on charger; other applications on the host closed before measuring.

| Round | vCPUs | nproc after boot | Started at |
|---|---|---|---|
| 1 | 2 | 2 | 30/11/2026 ...:.. |
| 2 | 1 | 1 | 30/11/2026 16:56 |
| 3 | 4 | 4 | 30/11/2026 17:00 |

## Notes on the measurements
- No configuration was re-measured.