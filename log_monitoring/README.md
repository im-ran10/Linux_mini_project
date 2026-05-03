# Real-Time Log Monitoring and Alert Generation Framework

> A professional terminal-based Linux utility written in C for an Operating Systems / Linux Systems subject.  
> Simulates lightweight real-time server monitoring tools such as `tail -f`, log watchers, and monitoring daemons.

---

## Table of Contents

1. [Project Overview](#project-overview)
2. [Project Structure](#project-structure)
3. [Architecture](#architecture)
4. [Core Features](#core-features)
5. [Build Instructions](#build-instructions)
6. [Running the Program](#running-the-program)
7. [Live Demo / Testing](#live-demo--testing)
8. [Dashboard Layout](#dashboard-layout)
9. [Configuration](#configuration)
10. [OS Concepts Demonstrated](#os-concepts-demonstrated)
11. [Submission Notes](#submission-notes)

---

## Project Overview

This project implements a **multi-threaded, real-time log file monitoring system** entirely in C using POSIX APIs. It continuously watches a log file for newly appended lines, classifies them by keyword severity, generates formatted alerts, displays a live terminal dashboard, stores alerts persistently, and exits gracefully on `CTRL+C`.

---

## Project Structure

```
log_monitoring/
├── main.c              ← Entry point, thread orchestration, signal handler
├── log_monitor.c       ← Monitoring thread (tail -f style reader)
├── log_monitor.h
├── alert_manager.c     ← Alert queue, processing, file logging, thresholds
├── alert_manager.h
├── dashboard.c         ← ANSI terminal dashboard rendering thread
├── dashboard.h
├── utils.c             ← Timestamp, ANSI colors, string helpers
├── utils.h
├── Makefile            ← Build system
├── server.log          ← Sample log file to monitor
├── alerts.log          ← Auto-generated alert history
└── README.md           ← This file
```

---

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│                        main.c                           │
│   - Initialises all subsystems                          │
│   - Spawns 3 pthreads                                   │
│   - Registers SIGINT handler                            │
│   - Waits for shutdown signal                           │
└──────────┬──────────────────────────────────────────────┘
           │
     ┌─────▼──────┐    AlertQueue     ┌───────────────────┐
     │  Monitor   │  ─────────────►   │  Alert Manager    │
     │  Thread    │  (producer)       │  Thread           │
     │            │                   │  (consumer)       │
     │ log_monitor│                   │ alert_manager.c   │
     │    .c      │                   │                   │
     │            │                   │ - Updates stats   │
     │ Reads new  │                   │ - Writes alerts   │
     │ lines from │                   │   to alerts.log   │
     │ server.log │                   │ - Checks ERROR    │
     │ every 250ms│                   │   threshold →     │
     └────────────┘                   │   CRITICAL alerts │
                                      └─────────┬─────────┘
                                                │
                                      ┌─────────▼─────────┐
                                      │  Dashboard Thread  │
                                      │  (dashboard.c)     │
                                      │                    │
                                      │  Reads shared      │
                                      │  stats & renders   │
                                      │  ANSI terminal UI  │
                                      │  every 1 second    │
                                      └────────────────────┘
```

### Thread Synchronization

| Resource              | Protection Mechanism               |
|-----------------------|------------------------------------|
| `AlertQueue`          | `pthread_mutex` + `pthread_cond`   |
| `AlertManager` stats  | `pthread_mutex` (`stats_lock`)     |
| `LogMonitor` position | `pthread_mutex` (`pos_lock`)       |
| Shutdown flag         | `volatile int g_running`           |

---

## Core Features

| Feature | Implementation |
|---|---|
| Real-time file monitoring | `fgets` polling loop with `clearerr`, 250 ms interval |
| Multi-threaded architecture | 3 `pthreads`: monitor, alert processor, dashboard |
| Keyword alert detection | `strcasestr` against keyword table (CRITICAL, FAILED, ERROR, WARNING) |
| Thread-safe alert queue | Circular FIFO with mutex + condition variables |
| ANSI terminal dashboard | Full-screen redraw using escape sequences |
| Alert history storage | Appended to `alerts.log` with session headers |
| Threshold CRITICAL alerts | 5 ERRORs within 30 seconds → CRITICAL SYSTEM ALERT |
| Graceful SIGINT handling | `sigaction(SIGINT)` → cleanup → `pthread_join` |

---

## Build Instructions

### Prerequisites

- Linux / Ubuntu / WSL2
- GCC toolchain
- POSIX pthreads (included in glibc)

### Compile with Makefile

```bash
# Navigate to project directory
cd log_monitoring

# Standard build
make

# OR manual single-command compilation
gcc *.c -o log_monitor -lpthread -D_GNU_SOURCE -std=c11 -Wall

# Debug build (with symbols)
make debug
```

### Expected output

```
[CC]  Compiling main.c ...
[CC]  Compiling log_monitor.c ...
[CC]  Compiling alert_manager.c ...
[CC]  Compiling dashboard.c ...
[CC]  Compiling utils.c ...
[LD]  Linking log_monitor ...
[OK]  Build complete → ./log_monitor
```

---

## Running the Program

### Terminal 1 – Start the monitor

```bash
# Monitor default file: server.log
./log_monitor

# Monitor a specific log file
./log_monitor /var/log/syslog

# Stop at any time
CTRL+C
```

### Terminal 2 – Inject test events

```bash
# Trigger a WARNING alert
echo "[$(date '+%Y-%m-%d %H:%M:%S')] WARNING: High CPU usage detected" >> server.log

# Trigger an ERROR alert
echo "[$(date '+%Y-%m-%d %H:%M:%S')] ERROR: Database connection failed" >> server.log

# Trigger a FAILED alert
echo "[$(date '+%Y-%m-%d %H:%M:%S')] FAILED: Backup job did not complete" >> server.log

# Trigger a CRITICAL alert
echo "[$(date '+%Y-%m-%d %H:%M:%S')] CRITICAL: Unauthorized access attempt!" >> server.log
```

### Demo using Makefile

```bash
# In Terminal 1
make run

# In Terminal 2 (while monitor is running)
make demo
```

---

## Live Demo / Testing

### Threshold CRITICAL Alert Test

Run the following in Terminal 2 to trigger the threshold alarm  
(5 ERRORs within 30 seconds):

```bash
for i in 1 2 3 4 5; do
    echo "[$(date '+%Y-%m-%d %H:%M:%S')] ERROR: Service failure #$i" >> server.log
    sleep 3
done
```

Within 30 seconds, the dashboard will display:

```
[CRITICAL] [CRITICAL SYSTEM ALERT]
5 ERROR events detected within 30 seconds!
```

---

## Dashboard Layout

```
==============================================================
              REAL-TIME LOG MONITORING SYSTEM
==============================================================
  Monitoring File      : server.log
  System Status        : ACTIVE
  Last Refresh         : 2026-05-03 10:30:25
--------------------------------------------------------------
  Logs Processed       : 128
  Total Alerts         : 9
  Warnings             : 3
  Errors               : 4
  FAILED               : 1
  Critical Alerts      : 1
--------------------------------------------------------------
  RECENT ALERTS
--------------------------------------------------------------
  [WARNING] 2026-05-03 10:28:10
  CPU usage at 85%

  [ERROR] 2026-05-03 10:29:44
  Database connection timeout

  [CRITICAL] 2026-05-03 10:30:01
  5 ERROR events detected within 30 seconds!

==============================================================
            Press CTRL+C to terminate monitoring
==============================================================
```

---

## Configuration

Edit the following constants in the header files to tune the system:

| Constant | File | Default | Description |
|---|---|---|---|
| `DEFAULT_LOG_FILE` | `main.c` | `server.log` | File to monitor |
| `ALERTS_LOG_FILE` | `alert_manager.h` | `alerts.log` | Alert history file |
| `ERROR_THRESHOLD` | `alert_manager.h` | `5` | ERRORs before CRITICAL |
| `ERROR_WINDOW_SECONDS` | `alert_manager.h` | `30` | Window for threshold check |
| `DASHBOARD_REFRESH_MS` | `utils.h` | `1000` | Dashboard refresh rate |
| `ALERT_QUEUE_SIZE` | `alert_manager.h` | `64` | Inter-thread queue depth |
| `MAX_RECENT_ALERTS` | `utils.h` | `10` | Alerts shown on dashboard |

---

## OS Concepts Demonstrated

| Concept | Where Used |
|---|---|
| **Multithreading** | Three `pthread_create` calls in `main.c` |
| **Mutex synchronization** | `pthread_mutex_t` in `AlertQueue`, `AlertManager`, `LogMonitor` |
| **Condition variables** | `pthread_cond_t` for producer/consumer queue blocking |
| **Signal handling** | `sigaction(SIGINT)` → graceful shutdown |
| **File I/O & seeking** | `fopen`, `fseek`, `fgets`, `clearerr` in `log_monitor.c` |
| **Linux system calls** | `stat()`, `usleep()`, `clock_gettime()` |
| **Shared memory** | `g_alert_queue`, `g_alert_manager`, `g_log_monitor` |
| **Real-time monitoring** | 250 ms polling loop mimicking `tail -f` |
| **ANSI terminal control** | Escape sequences in `dashboard.c` and `utils.h` |
| **Resource management** | Proper `fclose`, `pthread_join`, mutex destroy on exit |

---

## Submission Notes

- **Language**: Pure C (C11 standard)  
- **Platform**: Linux / Ubuntu / WSL2  
- **Libraries**: `pthread`, `signal.h`, `time.h`, `stdio.h`, `stdlib.h`, `string.h`, `unistd.h`  
- **Compilation**: `make` or `gcc *.c -o log_monitor -lpthread -D_GNU_SOURCE -std=c11`  
- **Author**: Operating Systems / Linux Systems – Final Year Project  
- **Purpose**: Demonstrates multithreading, synchronization, signal handling, and real-time I/O in a production-style Linux utility  

---

> *"The best monitoring systems are the ones you don't have to think about — until you need them."*
