#include <unistd.h>
#include <stdio.h>
#include <time.h>

#include "exec.h"
#include "types.h"

int to_run_or_not_to_run(const task_type *task, const struct tm *current_time){
	//on se déplace au bit de la minute désirée pour voir s'il vaut 1, si oui ça veut dire que c'est la minute attendue
	if(((task->timing.minutes>>current_time->tm_min)&1)==0){
		return 0;
	}

	if(((task->timing.hours>>current_time->tm_hour)&1)==0){
		return 0;
	}

	if(((task->timing.daysofweek>>current_time->tm_wday)&1)==0){
		return 0;
	}

	return 1;
}