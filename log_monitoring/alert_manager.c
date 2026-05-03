#include "alert_manager.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

void alert_queue_init(AlertQueue *q)
{
    memset(q, 0, sizeof(*q));
    q->head  = 0;
    q->tail  = 0;
    q->count = 0;
    pthread_mutex_init(&q->lock,      NULL);
    pthread_cond_init (&q->not_empty, NULL);
    pthread_cond_init (&q->not_full,  NULL);
}

void alert_queue_push(AlertQueue *q, const Alert *a)
{
    pthread_mutex_lock(&q->lock);
    while (q->count >= ALERT_QUEUE_SIZE)
        pthread_cond_wait(&q->not_full, &q->lock);

    memcpy(&q->queue[q->head], a, sizeof(Alert));
    q->head  = (q->head + 1) % ALERT_QUEUE_SIZE;
    q->count++;

    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->lock);
}

int alert_queue_pop(AlertQueue *q, Alert *out, int timeout_ms)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec  += timeout_ms / 1000;
    ts.tv_nsec += (timeout_ms % 1000) * 1000000L;
    if (ts.tv_nsec >= 1000000000L) {
        ts.tv_sec++;
        ts.tv_nsec -= 1000000000L;
    }

    pthread_mutex_lock(&q->lock);
    while (q->count == 0) {
        int rc = pthread_cond_timedwait(&q->not_empty, &q->lock, &ts);
        if (rc != 0) {
            pthread_mutex_unlock(&q->lock);
            return 0;
        }
    }

    memcpy(out, &q->queue[q->tail], sizeof(Alert));
    q->tail  = (q->tail + 1) % ALERT_QUEUE_SIZE;
    q->count--;

    pthread_cond_signal(&q->not_full);
    pthread_mutex_unlock(&q->lock);
    return 1;
}

void alert_queue_destroy(AlertQueue *q)
{
    pthread_mutex_destroy(&q->lock);
    pthread_cond_destroy (&q->not_empty);
    pthread_cond_destroy (&q->not_full);
}

void alert_manager_init(AlertManager *am)
{
    memset(am, 0, sizeof(*am));
    pthread_mutex_init(&am->stats_lock, NULL);

    am->log_fp = fopen(ALERTS_LOG_FILE, "a");
    if (am->log_fp == NULL) {
        perror("fopen alerts.log");
        return;
    }

    char ts[32];
    get_timestamp(ts, sizeof(ts));
    fprintf(am->log_fp,
            "\n==============================================\n"
            "  Session Started: %s\n"
            "==============================================\n", ts);
    fflush(am->log_fp);
}

static void write_alert_to_file(AlertManager *am, const Alert *a)
{
    if (!am->log_fp) return;
    fprintf(am->log_fp, "[%s] [%s]\n%s\n\n",
            a->timestamp, severity_to_string(a->severity), a->message);
    fflush(am->log_fp);
}

static void add_to_recent(AlertManager *am, const Alert *a)
{
    int idx = (am->recent_head + am->recent_count) % MAX_RECENT_ALERTS;
    memcpy(&am->recent_alerts[idx], a, sizeof(Alert));

    if (am->recent_count < MAX_RECENT_ALERTS) {
        am->recent_count++;
    } else {
        /* Overwrite oldest when the buffer is full */
        am->recent_head = (am->recent_head + 1) % MAX_RECENT_ALERTS;
    }
}

int check_error_threshold(AlertManager *am, AlertQueue *q)
{
    time_t now = time(NULL);

    pthread_mutex_lock(&am->stats_lock);

    int idx = am->error_time_idx % (ERROR_THRESHOLD + 1);
    am->error_times[idx] = now;
    am->error_time_idx++;

    int fired = 0;
    if (am->error_time_idx >= ERROR_THRESHOLD) {
        int oldest_idx = (am->error_time_idx - ERROR_THRESHOLD) % (ERROR_THRESHOLD + 1);
        if (difftime(now, am->error_times[oldest_idx]) <= ERROR_WINDOW_SECONDS)
            fired = 1;
    }

    pthread_mutex_unlock(&am->stats_lock);

    if (fired) {
        Alert ca;
        get_timestamp(ca.timestamp, sizeof(ca.timestamp));
        ca.severity = SEVERITY_CRITICAL;
        snprintf(ca.message, sizeof(ca.message),
                 "[CRITICAL SYSTEM ALERT] %d ERROR events detected within %d seconds!",
                 ERROR_THRESHOLD, ERROR_WINDOW_SECONDS);
        alert_queue_push(q, &ca);
    }

    return fired;
}

void alert_manager_process(AlertManager *am, AlertQueue *q, const Alert *a)
{
    pthread_mutex_lock(&am->stats_lock);
    am->total_alerts++;
    switch (a->severity) {
        case SEVERITY_WARNING:  am->total_warnings++;  break;
        case SEVERITY_ERROR:    am->total_errors++;    break;
        case SEVERITY_CRITICAL: am->total_criticals++; break;
        case SEVERITY_FAILED:   am->total_failed++;    break;
        default: break;
    }
    add_to_recent(am, a);
    pthread_mutex_unlock(&am->stats_lock);

    write_alert_to_file(am, a);

    if (a->severity == SEVERITY_ERROR || a->severity == SEVERITY_FAILED)
        check_error_threshold(am, q);
}

void alert_manager_destroy(AlertManager *am)
{
    if (am->log_fp) {
        char ts[32];
        get_timestamp(ts, sizeof(ts));
        fprintf(am->log_fp,
                "==============================================\n"
                "  Session Ended: %s\n"
                "  Alerts: %d | Warnings: %d | Errors: %d | Criticals: %d\n"
                "==============================================\n\n",
                ts, am->total_alerts, am->total_warnings,
                am->total_errors, am->total_criticals);
        fclose(am->log_fp);
        am->log_fp = NULL;
    }
    pthread_mutex_destroy(&am->stats_lock);
}
