#ifndef UTIL_H
#define UTIL_H

#include <task.h>
#include <time.h>
#include <stdbool.h>

bool is_number(const char *s);
int to_run_or_not_to_run(const task_type *task, const struct tm *current_time);

#endif