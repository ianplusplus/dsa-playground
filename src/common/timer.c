/*
 * timer.c - CLOCK_MONOTONIC never jumps when the system clock is
 * adjusted, which makes it the right clock for measuring durations.
 */
#include "common/timer.h"

#include <stdio.h>
#include <time.h>

double timer_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void timer_format(double s, char *buf, size_t size)
{
    if (s < 1e-6)      snprintf(buf, size, "%.0f ns", s * 1e9);
    else if (s < 1e-3) snprintf(buf, size, "%.1f us", s * 1e6);
    else if (s < 1.0)  snprintf(buf, size, "%.2f ms", s * 1e3);
    else               snprintf(buf, size, "%.2f s",  s);
}

void format_count(size_t n, char *buf, size_t size)
{
    if (n >= 1000000 && n % 1000000 == 0)  snprintf(buf, size, "%zuM", n / 1000000);
    else if (n >= 1000 && n % 1000 == 0)   snprintf(buf, size, "%zuK", n / 1000);
    else                                   snprintf(buf, size, "%zu", n);
}
