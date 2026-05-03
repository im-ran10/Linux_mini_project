#include "utils.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

void get_timestamp(char *buf, size_t buf_size)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info == NULL) {
        snprintf(buf, buf_size, "0000-00-00 00:00:00");
        return;
    }
    strftime(buf, buf_size, "%Y-%m-%d %H:%M:%S", tm_info);
}

const char *severity_to_string(AlertSeverity sev)
{
    switch (sev) {
        case SEVERITY_INFO:     return "INFO";
        case SEVERITY_WARNING:  return "WARNING";
        case SEVERITY_ERROR:    return "ERROR";
        case SEVERITY_CRITICAL: return "CRITICAL";
        case SEVERITY_FAILED:   return "FAILED";
        default:                return "UNKNOWN";
    }
}

const char *severity_to_color(AlertSeverity sev)
{
    switch (sev) {
        case SEVERITY_INFO:     return ANSI_BOLD_CYAN;
        case SEVERITY_WARNING:  return ANSI_BOLD_YELLOW;
        case SEVERITY_ERROR:    return ANSI_BOLD_RED;
        case SEVERITY_CRITICAL: return ANSI_BOLD_MAGENTA;
        case SEVERITY_FAILED:   return ANSI_BOLD_RED;
        default:                return ANSI_WHITE;
    }
}

void trim_newline(char *str)
{
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r'))
        str[--len] = '\0';
}

void safe_sleep_ms(int ms)
{
    if (ms > 0)
        usleep((useconds_t)(ms * 1000));
}
