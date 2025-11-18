#ifndef TASK_H
#define TASK_H

#include <stdint.h>
#include <stddef.h>
#include <timing.h>
#include <command.h>

typedef struct{
	uint64_t id;
	timing_type timing;
	command_type *cmd;
} task_type;

#endif