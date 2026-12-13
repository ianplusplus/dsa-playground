/*
 * timer.h - High-resolution wall clock used by the benchmarks.
 */
#ifndef TIMER_H
#define TIMER_H

#include <stddef.h>

double timer_now(void);                                /* seconds, monotonic */
void   timer_format(double seconds, char *buf, size_t size); /* "12.3 ms" */
void   format_count(size_t n, char *buf, size_t size);       /* "10K", "1M" */

#endif
