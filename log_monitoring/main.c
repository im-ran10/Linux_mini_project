#include "utils.h"
#include "alert_manager.h"
#include "log_monitor.h"
#include "dashboard.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>

#define DEFAULT_LOG_FILE "server.log"

static volatile int g_running = 1;

static AlertQueue   g_alert_queue;
static AlertManager g_alert_manager;
static LogMonitor   g_log_monitor;
static Dashboard    g_dashboard;

static pthread_t g_monitor_thread;
static pthread_t g_alert_thread;
static pthread_t g_dashboard_thread;

static void *alert_processing_thread(void *arg)
{
    AlertQueue *q = (AlertQueue *)arg;
    Alert a;

    while (g_running || q->count > 0) {
        if (alert_queue_pop(q, &a, 500))
            alert_manager_process(&g_alert_manager, q, &a);
    }
    return NULL;
}

static void sigint_handler(int sig)
{
    (void)sig;
    g_running = 0;
    log_monitor_stop(&g_log_monitor);
    dashboard_stop  (&g_dashboard);

    /* Wake the alert thread if it's blocked waiting on the queue */
    pthread_mutex_lock(&g_alert_queue.lock);
    pthread_cond_broadcast(&g_alert_queue.not_empty);
    pthread_mutex_unlock(&g_alert_queue.lock);
}

static int ensure_log_file_exists(const char *filename)
{
    struct stat st;
    if (stat(filename, &st) == 0)
        return 0;

    FILE *fp = fopen(filename, "w");
    if (!fp) {
        perror("fopen");
        return -1;
    }
    fprintf(fp, "# Log file created by Real-Time Log Monitoring System\n");
    fclose(fp);

    printf(ANSI_BOLD_YELLOW "[INFO] '%s' not found — created empty log file.\n" ANSI_RESET,
           filename);
    return 0;
}

int main(int argc, char *argv[])
{
    const char *log_file = (argc > 1) ? argv[1] : DEFAULT_LOG_FILE;

    printf(ANSI_BOLD_CYAN
           "\n============================================================\n"
           "    Real-Time Log Monitoring and Alert Generation Framework\n"
           "============================================================\n" ANSI_RESET);
    printf(ANSI_BOLD_WHITE "  Monitoring : " ANSI_CYAN "%s\n" ANSI_RESET, log_file);
    printf(ANSI_BOLD_WHITE "  Alerts log : " ANSI_CYAN "%s\n" ANSI_RESET, ALERTS_LOG_FILE);
    printf(ANSI_BOLD_WHITE "  Threshold  : " ANSI_CYAN "%d ERRORs in %d seconds → CRITICAL\n" ANSI_RESET,
           ERROR_THRESHOLD, ERROR_WINDOW_SECONDS);
    printf(ANSI_BOLD_CYAN "============================================================\n" ANSI_RESET);
    fflush(stdout);

    if (ensure_log_file_exists(log_file) != 0) {
        fprintf(stderr, "Fatal: cannot access '%s'\n", log_file);
        return EXIT_FAILURE;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    alert_queue_init  (&g_alert_queue);
    alert_manager_init(&g_alert_manager);

    if (log_monitor_init(&g_log_monitor, log_file, &g_alert_queue) != 0) {
        fprintf(stderr, "Fatal: log monitor init failed\n");
        return EXIT_FAILURE;
    }

    dashboard_init(&g_dashboard, log_file, &g_alert_manager, &g_log_monitor);

    safe_sleep_ms(1500);

    pthread_create(&g_monitor_thread,   NULL, log_monitor_run,         &g_log_monitor);
    pthread_create(&g_alert_thread,     NULL, alert_processing_thread, &g_alert_queue);
    pthread_create(&g_dashboard_thread, NULL, dashboard_run,           &g_dashboard);

    while (g_running)
        sleep(1);

    log_monitor_stop(&g_log_monitor);
    dashboard_stop  (&g_dashboard);

    pthread_join(g_monitor_thread,   NULL);
    pthread_join(g_alert_thread,     NULL);
    pthread_join(g_dashboard_thread, NULL);

    dashboard_destroy    (&g_dashboard);
    log_monitor_destroy  (&g_log_monitor);
    alert_manager_destroy(&g_alert_manager);
    alert_queue_destroy  (&g_alert_queue);

    printf(ANSI_BOLD_GREEN "[SYSTEM] All resources released. Goodbye.\n" ANSI_RESET);
    return EXIT_SUCCESS;
}
