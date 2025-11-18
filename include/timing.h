#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>
#include <time.h>

typedef struct{
	uint64_t minutes;
	uint32_t hours;
	uint8_t daysofweek;
} timing_type;

#endif