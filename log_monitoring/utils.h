#ifndef UTILS_H
#define UTILS_H

#include <time.h>
#include <stddef.h>

/* ANSI color codes */
#define ANSI_RESET        "\033[0m"
#define ANSI_RED          "\033[31m"
#define ANSI_GREEN        "\033[32m"
#define ANSI_YELLOW       "\033[33m"
#define ANSI_CYAN         "\033[36m"
#define ANSI_WHITE        "\033[37m"
#define ANSI_BOLD         "\033[1m"
#define ANSI_BOLD_RED     "\033[1;31m"
#define ANSI_BOLD_GREEN   "\033[1;32m"
#define ANSI_BOLD_YELLOW  "\033[1;33m"
#define ANSI_BOLD_BLUE    "\033[1;34m"
#define ANSI_BOLD_CYAN    "\033[1;36m"
#define ANSI_BOLD_WHITE   "\033[1;37m"
#define ANSI_BOLD_MAGENTA "\033[1;35m"
#define ANSI_BG_RED       "\033[41m"

/* Cursor control */
#define ANSI_CLEAR_SCREEN "\033[2J\033[H"
#define ANSI_HIDE_CURSOR  "\033[?25l"
#define ANSI_SHOW_CURSOR  "\033[?25h"
#define ANSI_MOVE_HOME    "\033[H"

/* Limits */
#define MAX_LINE_LEN         1024
#define MAX_ALERT_MSG_LEN    512
#define MAX_RECENT_ALERTS    10
#define DASHBOARD_REFRESH_MS 1000

typedef enum {
    SEVERITY_INFO     = 0,
    SEVERITY_WARNING  = 1,
    SEVERITY_ERROR    = 2,
    SEVERITY_CRITICAL = 3,
    SEVERITY_FAILED   = 4
} AlertSeverity;

void        get_timestamp(char *buf, size_t buf_size);
const char *severity_to_string(AlertSeverity sev);
const char *severity_to_color(AlertSeverity sev);
void        trim_newline(char *str);
void        safe_sleep_ms(int ms);

#endif
