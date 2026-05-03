# =============================================================================
# Makefile – Real-Time Log Monitoring and Alert Generation Framework
# =============================================================================
#
# Targets:
#   make          → build the release binary  (log_monitor)
#   make debug    → build with debug symbols  (log_monitor_debug)
#   make clean    → remove generated binaries and object files
#   make run      → build and start the monitor on server.log
#   make demo     → open a second shell and inject sample log events
#
# Usage:
#   make
#   ./log_monitor [logfile]      # default logfile: server.log
# =============================================================================

CC      = gcc
CFLAGS  = -Wall -Wextra -Wpedantic -std=c11 -D_GNU_SOURCE
LDFLAGS = -lpthread

# Source files and corresponding object files
SRCS    = main.c log_monitor.c alert_manager.c dashboard.c utils.c
OBJS    = $(SRCS:.c=.o)

TARGET       = log_monitor
TARGET_DEBUG = log_monitor_debug

# Default log file used by 'make run' and 'make demo'
LOG_FILE = server.log

# =============================================================================
# Phony targets (not real files)
# =============================================================================
.PHONY: all debug clean run demo help

# =============================================================================
# Default target: release build
# =============================================================================
all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "[LD]  Linking $(TARGET) ..."
	$(CC) $(CFLAGS) -O2 -o $@ $^ $(LDFLAGS)
	@echo "[OK]  Build complete → ./$(TARGET)"

# =============================================================================
# Debug build (no optimisation, full debug symbols)
# =============================================================================
debug: CFLAGS += -g -O0 -DDEBUG
debug: $(OBJS)
	@echo "[LD]  Linking $(TARGET_DEBUG) ..."
	$(CC) $(CFLAGS) -o $(TARGET_DEBUG) $^ $(LDFLAGS)
	@echo "[OK]  Debug build complete → ./$(TARGET_DEBUG)"

# =============================================================================
# Pattern rule: compile each .c → .o
# =============================================================================
%.o: %.c
	@echo "[CC]  Compiling $< ..."
	$(CC) $(CFLAGS) -c -o $@ $<

# =============================================================================
# Header dependencies (so changes to headers trigger recompilation)
# =============================================================================
main.o:          main.c          utils.h alert_manager.h log_monitor.h dashboard.h
log_monitor.o:   log_monitor.c   log_monitor.h alert_manager.h utils.h
alert_manager.o: alert_manager.c alert_manager.h utils.h
dashboard.o:     dashboard.c     dashboard.h alert_manager.h log_monitor.h utils.h
utils.o:         utils.c         utils.h

# =============================================================================
# Run the monitor
# =============================================================================
run: all
	@echo "[RUN] Starting log monitor on $(LOG_FILE) ..."
	./$(TARGET) $(LOG_FILE)

# =============================================================================
# Demo: inject sample log lines (run in a separate terminal while monitor runs)
# =============================================================================
demo:
	@echo "[DEMO] Injecting sample log events into $(LOG_FILE) ..."
	@sleep 1 && echo "[2026-05-03 10:00:01] INFO: Service started"               >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:05] WARNING: High memory usage detected" >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:08] ERROR: Database connection timeout"  >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:12] INFO: Retrying connection..."        >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:15] ERROR: Authentication FAILED"        >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:18] WARNING: CPU usage 85%"              >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:21] ERROR: Disk quota exceeded"          >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:24] CRITICAL: Unauthorized access!"      >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:27] ERROR: Network interface down"       >> $(LOG_FILE)
	@sleep 1 && echo "[2026-05-03 10:00:30] FAILED: Backup job failed"           >> $(LOG_FILE)
	@echo "[DEMO] Done. Check the monitor dashboard."

# =============================================================================
# Clean build artifacts
# =============================================================================
clean:
	@echo "[CLN] Removing build artifacts ..."
	rm -f $(OBJS) $(TARGET) $(TARGET_DEBUG)
	@echo "[OK]  Clean complete."

# =============================================================================
# Help
# =============================================================================
help:
	@echo ""
	@echo "  Real-Time Log Monitoring Framework – Makefile Help"
	@echo "  =================================================="
	@echo "  make            Build release binary ($(TARGET))"
	@echo "  make debug      Build debug binary   ($(TARGET_DEBUG))"
	@echo "  make run        Build and run on $(LOG_FILE)"
	@echo "  make demo       Inject sample events into $(LOG_FILE)"
	@echo "  make clean      Remove binaries and .o files"
	@echo "  make help       Show this message"
	@echo ""
	@echo "  Manual compilation:"
	@echo "    gcc *.c -o log_monitor -lpthread -D_GNU_SOURCE -std=c11"
	@echo ""
