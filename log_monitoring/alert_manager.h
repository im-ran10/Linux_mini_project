#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

#include "utils.h"
#include <stdio.h>
#include <pthread.h>
#include <time.h>

#define ALERT_QUEUE_SIZE      64
#define ALERTS_LOG_FILE       "alerts.log"
#define ERROR_THRESHOLD       5
#define ERROR_WINDOW_SECONDS  30

typedef struct {
    char          timestamp[32];
    AlertSeverity severity;
    char          message[MAX_ALERT_MSG_LEN];
} Alert;

/* Thread-safe queue between monitor thread (producer) and alert thread (consumer) */
typedef struct {
    Alert           queue[ALERT_QUEUE_SIZE];
    int             head;
    int             tail;
    int             count;
    pthread_mutex_t lock;
    pthread_cond_t  not_empty;
    pthread_cond_t  not_full;
} AlertQueue;

typedef struct {
    int  total_warnings;
    int  total_errors;
    int  total_criticals;
    int  total_failed;
    int  total_alerts;

    /* Ring buffer of recent alerts shown on the dashboard */
    Alert recent_alerts[MAX_RECENT_ALERTS];
    int   recent_head;
    int   recent_count;

    /* Track timestamps of recent errors for threshold detection */
    time_t error_times[ERROR_THRESHOLD + 1];
    int    error_time_idx;

    FILE           *log_fp;
    pthread_mutex_t stats_lock;
} AlertManager;

void alert_queue_init(AlertQueue *q);
void alert_queue_push(AlertQueue *q, const Alert *a);
int  alert_queue_pop(AlertQueue *q, Alert *out, int timeout_ms);
void alert_queue_destroy(AlertQueue *q);

void alert_manager_init(AlertManager *am);
void alert_manager_process(AlertManager *am, AlertQueue *q, const Alert *a);
void alert_manager_destroy(AlertManager *am);
int  check_error_threshold(AlertManager *am, AlertQueue *q);

#endif
