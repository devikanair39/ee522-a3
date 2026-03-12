# EE P 522 — Assignment 3: Context Switch Latency on Raspberry Pi 4

**Course:** EE P 522 A Wi 26 — Embedded and Real-Time Systems  
**Author:** Devika Nair  
**University of Washington — Professional Master's Program**  
**Date:** March 2026

---

## Overview

This repository contains all deliverables for Assignment 3 (Creative Stage). The project is a qualitative study measuring **context switch latency** on a Raspberry Pi 4 Model B running standard Linux, comparing the default scheduler (`SCHED_OTHER`) against the real-time scheduler (`SCHED_FIFO`).

### Key Results

| Scheduler | Best Case | Worst Case | Variance |
|-----------|-----------|------------|----------|
| SCHED_OTHER | 5.61 µs | 10.55 µs | 88% |
| SCHED_FIFO  | 6.38 µs | 6.84 µs  | 7%  |

**Key finding:** `SCHED_FIFO` does not improve average speed — it improves **determinism**. Worst-case latency drops 35% and run-to-run variance drops from 88% to 7%.

---

## Repository Structure

```
ee522-a3/
├── code/
│   ├── ctx_switch.c      # Benchmark source (~120 lines, C11/POSIX)
│   └── Makefile          # Build targets for normal and RT modes
├── report/
│   └── A3_Report.docx    # Full written report (11 sections)
├── presentation/
│   └── A3_Final.pptx     # 11-slide presentation deck
├── terminal_output.png   # Screenshot of all 6 benchmark runs on Pi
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
gcc -O2 -std=c11 -o ctx_switch ctx_switch.c -lpthread -lrt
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

### Expected Output
```
Context Switch Latency Benchmark
Board      : Raspberry Pi 4 Model B
Switches   : 10000
Scheduler  : SCHED_OTHER (normal)

Run 1 → Avg per switch :  8.35 µs  | 8352 ns |
Run 2 → Avg per switch : 10.55 µs  | 10548 ns |  ← worst case
Run 3 → Avg per switch :  5.61 µs  | 5622 ns |
```

---

## Methodology

- **Two POSIX threads** (`thread_ping` / `thread_pong`) exchange control via semaphores, forcing real kernel-mediated context switches
- **Both threads pinned to CPU core 0** via `sched_setaffinity` — eliminates cross-core migration overhead
- **10,000 switches per run** averaged for statistical stability
- **3 runs per scheduler** to characterise run-to-run variance
- **Timer:** `clock_gettime(CLOCK_MONOTONIC)` — ARM generic timer at 54 MHz (~18 ns resolution)
- Timer start/stop placed **inside threads** to exclude thread creation and join overhead

---

## Self-Assessment vs Assignment 2

| A2 Gap | A3 Fix |
|--------|--------|
| Section 6: four qualitative sentences, no data | Six benchmark trials with concrete µs bounds |
| Q13 (context switch time) not attempted | Answered: 6–11 µs (SCHED_OTHER), 6.4–6.8 µs (SCHED_FIFO) |
| Used `clock()` (ms resolution) | Used `clock_gettime(CLOCK_MONOTONIC)` (ns resolution) |

---

## Deliverables

| File | Description |
|------|-------------|
| `code/ctx_switch.c` | Full benchmark source code |
| `code/Makefile` | Build system |
| `report/A3_Report.docx` | Written report (~16 pages, 11 sections) |
| `presentation/A3_Final.pptx` | Presentation slides (11 slides) |
| `terminal_output.png` | Terminal screenshot of all 6 runs |

---

## References

1. D. Molloy, *Exploring Raspberry Pi*, Wiley, 2016
2. W. Stallings, *Operating Systems: Internals and Design Principles*, 9th ed., Pearson, 2018
3. Linux Programmer's Manual, `clock_gettime(2)`
4. Linux Programmer's Manual, `sched(7)`
5. ARM Cortex-A72 Technical Reference Manual, ARM Limited, 2015
