#ifndef LOG_MONITOR_H
#define LOG_MONITOR_H

#include "utils.h"
#include "alert_manager.h"

#include <stdio.h>
#include <pthread.h>

typedef struct {
    const char   *keyword;
    AlertSeverity severity;
} KeywordEntry;

typedef struct {
    const char     *filename;
    FILE           *fp;
    long            last_pos;
    int             running;
    long            lines_processed;
    AlertQueue     *alert_queue;
    pthread_mutex_t pos_lock;
} LogMonitor;

int  log_monitor_init(LogMonitor *lm, const char *filename, AlertQueue *queue);
void *log_monitor_run(void *arg);
void log_monitor_stop(LogMonitor *lm);
void log_monitor_destroy(LogMonitor *lm);
AlertSeverity classify_line(const char *line);

#endif
