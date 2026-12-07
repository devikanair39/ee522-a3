# EE P 522 — Assignment 3: Context Switch Latency on Raspberry Pi 4

**Course:** EE P 522 A Wi 26 — Embedded and Real-Time Systems  
**Author:** Devika Nair  
**University of Washington — Professional Master's Program**  
**Date:** March 2026

---

## Overview

This repository contains all deliverables for Assignment 3 (Creative Stage). The project measures **context switch latency** on a Raspberry Pi 4 Model B running standard Linux, comparing the default scheduler (`SCHED_OTHER`) against the real-time scheduler (`SCHED_FIFO`).

### Key Results

Each value is the **average time per handoff over one run** (10,000 handoffs). Three runs per scheduler.

| Scheduler | Run averages (µs) | Lowest run | Highest run | Spread (highest ÷ lowest − 1) |
|-----------|-------------------|------------|-------------|-------------------------------|
| SCHED_OTHER | 8.35, 10.55, 5.61 | 5.61 µs | 10.55 µs | 88% |
| SCHED_FIFO  | 6.57, 6.38, 6.84  | 6.38 µs | 6.84 µs  | 7%  |

**Key finding:** `SCHED_FIFO` does not make the average handoff faster — it makes it **consistent from run to run**. The highest run average drops from 10.55 µs to 6.84 µs (35% lower), and the spread between runs drops from 88% to 7%.

These are per-run averages, so they show run-to-run consistency, not per-switch worst-case (tail) latency.

---

## Repository Structure

```
ee522-a3/
├── code/
│   ├── ctx_switch.c      # Benchmark source (C11/POSIX)
│   └── Makefile          # Build targets for normal and RT modes
├── report/
│   └── A3_Report.docx    # Full written report (11 sections)
├── presentation/
│   └── A3_Final.pptx     # 11-slide presentation deck
├── terminal_output.png   # Summary image of all 6 benchmark runs on the Pi
└── README.md
```

---

## Building and Running

### Prerequisites
- Raspberry Pi 4 running Raspberry Pi OS Bullseye (64-bit)
- GCC 10+ with pthreads and librt

### Build
```bash
cd code
make
```

Or manually:
```bash
gcc -O2 -Wall -std=c11 -o ctx_switch ctx_switch.c -lpthread -lrt
```

### Run

**Default scheduler (SCHED_OTHER):**
```bash
./ctx_switch
```

**Real-time scheduler (SCHED_FIFO, priority 50):**
```bash
sudo ./ctx_switch rt
```

Each invocation does one run. Run it three times per scheduler to reproduce the table above.

### Output format
```
Context Switch Latency Benchmark
Board    : Raspberry Pi 4 Model B
Switches : 10000
Scheduler: SCHED_OTHER (normal)
----------------------------------
Total time    : <ms> ms
Avg per switch: <us> us  (<ns> ns)

Interpretation:
  ...
```

The six recorded runs on the Pi (avg per switch):

| Run | Scheduler | µs | ns |
|-----|-----------|----|----|
| 1 | SCHED_OTHER | 8.35 | 8352 |
| 2 | SCHED_OTHER | 10.55 | 10548 |
| 3 | SCHED_OTHER | 5.61 | 5612 |
| 4 | SCHED_FIFO | 6.57 | 6573 |
| 5 | SCHED_FIFO | 6.38 | 6381 |
| 6 | SCHED_FIFO | 6.84 | 6843 |

An earlier first run, before the six above, averaged **1.33 µs** per handoff, 4–8× faster than every run after it. It isn't in the table. Since the threads aren't pinned, a likely explanation is that both threads shared one core on that run (real same-core switches), while later runs paid for cross-core wakeups. This hasn't been verified yet.

---

## Methodology

- **Two POSIX threads** (`thread_ping` / `thread_pong`) hand control back and forth with two semaphores (`sem_post` / `sem_wait`), 5,000 round trips = 10,000 handoffs per run
- **Threads are not pinned to a core.** The scheduler can place them on the same core or on different cores, so a handoff can be a same-core context switch or a cross-core wakeup. The measured time is the full handoff cost (semaphore syscalls + scheduler + wakeup), an upper bound on the bare context switch
- **Scheduler is set per thread** with `pthread_attr_setschedpolicy` and `PTHREAD_EXPLICIT_SCHED` (`SCHED_FIFO` priority 50 in `rt` mode; needs `sudo`)
- **Average per handoff** = total time ÷ 10,000
- **3 runs per scheduler** to see run-to-run variation
- **Timer:** `clock_gettime(CLOCK_MONOTONIC)` — ARM generic timer at 54 MHz (~18 ns resolution)
- Timer start/stop placed **inside threads** to exclude thread creation and join overhead

---

## Limitations and next steps

- Threads aren't pinned, so same-core switches and cross-core wakeups are mixed together. Pinning both threads to one core (`sched_setaffinity` or `taskset -c 0`) would isolate the context switch itself
- Only averages are recorded. Timing each handoff would give p50 / p99 / max, the real worst-case numbers for real-time work
- No background load and no fixed CPU frequency. The Pi's default frequency governor can change clock speed between runs, which likely adds to the `SCHED_OTHER` spread
- The timer stops after `thread_pong`'s last `sem_post`, so the final handoff back to `thread_ping` isn't counted (9,999 of 10,000, a 0.01% effect)

---

## Self-Assessment vs Assignment 2

| A2 Gap | A3 Fix |
|--------|--------|
| Section 6: four qualitative sentences, no data | Six benchmark trials with concrete µs bounds |
| Q13 (context switch time) not attempted | Answered: 5.61–10.55 µs (SCHED_OTHER), 6.38–6.84 µs (SCHED_FIFO), per-run averages |
| Used `clock()` (ms resolution) | Used `clock_gettime(CLOCK_MONOTONIC)` (ns resolution) |

---

## Deliverables

| File | Description |
|------|-------------|
| `code/ctx_switch.c` | Full benchmark source code |
| `code/Makefile` | Build system |
| `report/A3_Report.docx` | Written report (~16 pages, 11 sections) |
| `presentation/A3_Final.pptx` | Presentation slides (11 slides) |

> **Note:** the report and slides were written before this README was corrected. They say both threads were pinned to core 0 and attribute the 1.33 µs run to a cold instruction cache. The code does not pin threads, and a cold cache would make a run slower, not faster. This README reflects what the code actually does.
| `terminal_output.png` | Summary image of all 6 runs |

---

## References

1. D. Molloy, *Exploring Raspberry Pi*, Wiley, 2016
2. W. Stallings, *Operating Systems: Internals and Design Principles*, 9th ed., Pearson, 2018
3. Linux Programmer's Manual, `clock_gettime(2)`
4. Linux Programmer's Manual, `sched(7)`
5. ARM Cortex-A72 Technical Reference Manual, ARM Limited, 2015
