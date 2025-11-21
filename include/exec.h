#ifndef EXEC_H
#define EXEC_H
#include<stdint.h>
#include "task.h"

uint16_t execute_simple_command(struct command *cmd, int fd_out, int fd_err);
uint16_t execute_command(struct command *cmd, int fd_out, int fd_err);
void run_task(struct task * t); 

#endif