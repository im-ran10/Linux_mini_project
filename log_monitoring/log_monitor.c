#include "log_monitor.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

/* Check higher severity keywords first so CRITICAL beats ERROR */
static const KeywordEntry KEYWORD_TABLE[] = {
    { "CRITICAL", SEVERITY_CRITICAL },
    { "ERROR",    SEVERITY_ERROR    },
    { "FAILED",   SEVERITY_FAILED   },
    { "WARNING",  SEVERITY_WARNING  },
    { "WARN",     SEVERITY_WARNING  },
    { NULL,       SEVERITY_INFO     }
};

AlertSeverity classify_line(const char *line)
{
    for (int i = 0; KEYWORD_TABLE[i].keyword != NULL; i++) {
        if (strcasestr(line, KEYWORD_TABLE[i].keyword) != NULL)
            return KEYWORD_TABLE[i].severity;
    }
    return SEVERITY_INFO;
}

int log_monitor_init(LogMonitor *lm, const char *filename, AlertQueue *queue)
{
    memset(lm, 0, sizeof(*lm));
    lm->filename    = filename;
    lm->alert_queue = queue;
    lm->running     = 1;

    pthread_mutex_init(&lm->pos_lock, NULL);

    lm->fp = fopen(filename, "r");
    if (!lm->fp) {
        perror("fopen");
        return -1;
    }

    /* Start from end of file — only watch new lines */
    if (fseek(lm->fp, 0, SEEK_END) != 0) {
        perror("fseek");
        fclose(lm->fp);
        return -1;
    }

    lm->last_pos        = ftell(lm->fp);
    lm->lines_processed = 0;
    return 0;
}

void *log_monitor_run(void *arg)
{
    LogMonitor *lm = (LogMonitor *)arg;
    char line[MAX_LINE_LEN];

    while (lm->running) {
        fseek(lm->fp, lm->last_pos, SEEK_SET);

        while (fgets(line, sizeof(line), lm->fp) != NULL) {
            trim_newline(line);
            if (line[0] == '\0') continue;

            pthread_mutex_lock(&lm->pos_lock);
            lm->last_pos = ftell(lm->fp);
            lm->lines_processed++;
            pthread_mutex_unlock(&lm->pos_lock);

            AlertSeverity sev = classify_line(line);
            if (sev != SEVERITY_INFO) {
                Alert a;
                get_timestamp(a.timestamp, sizeof(a.timestamp));
                a.severity = sev;
                strncpy(a.message, line, MAX_ALERT_MSG_LEN - 1);
                a.message[MAX_ALERT_MSG_LEN - 1] = '\0';
                alert_queue_push(lm->alert_queue, &a);
            }
        }

        clearerr(lm->fp);
        safe_sleep_ms(250);
    }

    return NULL;
}

void log_monitor_stop(LogMonitor *lm)
{
    lm->running = 0;
}

void log_monitor_destroy(LogMonitor *lm)
{
    if (lm->fp) {
        fclose(lm->fp);
        lm->fp = NULL;
    }
    pthread_mutex_destroy(&lm->pos_lock);
}
