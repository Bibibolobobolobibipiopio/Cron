#ifndef EXEC_H
#define EXEC_H
#include<stdint.h>
#include "types.h"

uint16_t execute_simple_command(struct command *cmd, int fd_out, int fd_err);
uint16_t execute_command(struct command *cmd, int fd_out, int fd_err);
uint16_t run_task(task_type * t); 

#endif