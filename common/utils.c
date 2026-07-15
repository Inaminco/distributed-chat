#include "utils.h"
#include <stdio.h>
#include <stdarg.h>
#include <time.h>

void print_timestamp(char *buf, size_t bufsize) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buf, bufsize, "%H:%M:%S", t);
}

void print_colored(const char *color, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    printf("%s", color);
    vprintf(fmt, args);
    printf("%s", COLOR_RESET);
    fflush(stdout);

    va_end(args);
}
