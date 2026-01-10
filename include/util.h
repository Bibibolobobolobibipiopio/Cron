#ifndef UTIL_H
#define UTIL_H

#include <types.h>
#include <time.h>
#include <stdbool.h>

//varaiables globales
extern task_type tasks[];
extern size_t tasks_count;

bool is_number(const char *s);
int to_run_or_not_to_run(const task_type *task, const struct tm *current_time);
int load_all_tasks(void);
void cooldown(void);
int comparer_string (const void *string1, const void *string2);
int read_uint16_be(const char *path, uint16_t *out);
void add_task(const task_type *t);

void print_timing_value(uint64_t map, int max_val);
void read_print_cmd(int fd, uint16_t type, uint32_t count);

// tasks_list *create_tasks_list(void);
// void free_tasks_list(tasks_list *list);
// task_type *add_tasks_list(tasks_list *list, task_type *task);
//int rm_tasks_list(tasks_list *list, uint64_t task_id);


#endif