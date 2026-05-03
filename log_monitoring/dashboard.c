#include "dashboard.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>
#include <pthread.h>

static void print_line(char ch, int width)
{
    for (int i = 0; i < width; i++) putchar(ch);
    putchar('\n');
}

static void print_centered(const char *text, int width)
{
    int len     = (int)strlen(text);
    int padding = (width - len) / 2;
    if (padding < 0) padding = 0;
    printf("%*s%s\n", padding, "", text);
}

void dashboard_draw(Dashboard *dash)
{
    char ts[32];
    get_timestamp(ts, sizeof(ts));

    printf(ANSI_MOVE_HOME);

    /* Header */
    printf(ANSI_BOLD_CYAN);
    print_line('=', DASHBOARD_WIDTH);
    printf(ANSI_BOLD_WHITE);
    print_centered("REAL-TIME LOG MONITORING SYSTEM", DASHBOARD_WIDTH);
    printf(ANSI_BOLD_CYAN);
    print_line('=', DASHBOARD_WIDTH);
    printf(ANSI_RESET);

    /* Status */
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_CYAN "%s\n" ANSI_RESET,
           "Monitoring File", dash->monitored_file);
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_BOLD_GREEN "ACTIVE\n" ANSI_RESET);
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_CYAN "%s\n" ANSI_RESET,
           "Last Refresh", ts);

    printf(ANSI_BOLD_CYAN);
    print_line('-', DASHBOARD_WIDTH);
    printf(ANSI_RESET);

    /* Grab stats under lock */
    long lines_proc = 0;
    int warnings = 0, errors = 0, criticals = 0, failed = 0, total_a = 0;

    pthread_mutex_lock(&dash->log_monitor->pos_lock);
    lines_proc = dash->log_monitor->lines_processed;
    pthread_mutex_unlock(&dash->log_monitor->pos_lock);

    pthread_mutex_lock(&dash->alert_manager->stats_lock);
    warnings   = dash->alert_manager->total_warnings;
    errors     = dash->alert_manager->total_errors;
    criticals  = dash->alert_manager->total_criticals;
    failed     = dash->alert_manager->total_failed;
    total_a    = dash->alert_manager->total_alerts;
    pthread_mutex_unlock(&dash->alert_manager->stats_lock);

    /* Stats */
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_BOLD_WHITE "%ld\n" ANSI_RESET, "Logs Processed", lines_proc);
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_BOLD_WHITE "%d\n"  ANSI_RESET, "Total Alerts",   total_a);
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_BOLD_YELLOW "%d\n" ANSI_RESET, "Warnings",       warnings);
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_BOLD_RED "%d\n"    ANSI_RESET, "Errors",         errors);
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_BOLD_RED "%d\n"    ANSI_RESET, "FAILED",         failed);
    printf(ANSI_BOLD_WHITE "  %-20s" ANSI_RESET ": " ANSI_BOLD_MAGENTA "%d\n" ANSI_RESET, "Critical Alerts", criticals);

    /* Recent alerts section */
    printf(ANSI_BOLD_CYAN);
    print_line('-', DASHBOARD_WIDTH);
    printf(ANSI_BOLD_WHITE "  RECENT ALERTS\n" ANSI_RESET);
    printf(ANSI_BOLD_CYAN);
    print_line('-', DASHBOARD_WIDTH);
    printf(ANSI_RESET);

    Alert snapshot[MAX_RECENT_ALERTS];
    int   snap_head = 0, snap_count = 0;

    pthread_mutex_lock(&dash->alert_manager->stats_lock);
    snap_head  = dash->alert_manager->recent_head;
    snap_count = dash->alert_manager->recent_count;
    memcpy(snapshot, dash->alert_manager->recent_alerts, sizeof(snapshot));
    pthread_mutex_unlock(&dash->alert_manager->stats_lock);

    if (snap_count == 0) {
        printf("  " ANSI_CYAN "(no alerts yet)\n" ANSI_RESET);
    } else {
        for (int i = 0; i < snap_count; i++) {
            int idx = (snap_head + i) % MAX_RECENT_ALERTS;
            const Alert *a = &snapshot[idx];
            printf("  %s[%s]" ANSI_RESET ANSI_BOLD_WHITE " %s\n" ANSI_RESET
                   "  " ANSI_CYAN "%s\n\n" ANSI_RESET,
                   severity_to_color(a->severity),
                   severity_to_string(a->severity),
                   a->timestamp,
                   a->message);
        }
    }

    /* Footer */
    printf(ANSI_BOLD_CYAN);
    print_line('=', DASHBOARD_WIDTH);
    printf(ANSI_BOLD_WHITE);
    print_centered("Press CTRL+C to terminate monitoring", DASHBOARD_WIDTH);
    printf(ANSI_BOLD_CYAN);
    print_line('=', DASHBOARD_WIDTH);
    printf(ANSI_RESET);

    fflush(stdout);
}

void dashboard_init(Dashboard *dash, const char *filename,
                    AlertManager *am, LogMonitor *lm)
{
    dash->running        = 1;
    dash->monitored_file = filename;
    dash->alert_manager  = am;
    dash->log_monitor    = lm;

    printf(ANSI_HIDE_CURSOR);
    printf(ANSI_CLEAR_SCREEN);
    fflush(stdout);
}

void *dashboard_run(void *arg)
{
    Dashboard *dash = (Dashboard *)arg;
    while (dash->running) {
        dashboard_draw(dash);
        safe_sleep_ms(DASHBOARD_REFRESH_MS);
    }
    return NULL;
}

void dashboard_stop(Dashboard *dash)
{
    dash->running = 0;
}

void dashboard_destroy(Dashboard *dash)
{
    printf(ANSI_SHOW_CURSOR);
    printf(ANSI_CLEAR_SCREEN);
    printf(ANSI_BOLD_GREEN "\n  Monitoring terminated gracefully.\n" ANSI_RESET);
    fflush(stdout);
    (void)dash;
}
