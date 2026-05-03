#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "utils.h"
#include "alert_manager.h"
#include "log_monitor.h"

#include <pthread.h>

#define DASHBOARD_WIDTH 62

typedef struct {
    int            running;
    const char    *monitored_file;
    AlertManager  *alert_manager;
    LogMonitor    *log_monitor;
} Dashboard;

void  dashboard_init(Dashboard *dash, const char *filename,
                     AlertManager *am, LogMonitor *lm);
void *dashboard_run(void *arg);
void  dashboard_stop(Dashboard *dash);
void  dashboard_destroy(Dashboard *dash);
void  dashboard_draw(Dashboard *dash);

#endif
