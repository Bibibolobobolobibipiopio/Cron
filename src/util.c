#include <ctype.h>
#include <stdbool.h>
#include <string.h>
#include <util.h>

bool is_number(const char *s){
    if(!s || *s=='\0') return false;
    while(*s){
        unsigned char c = (unsigned char)*s;
        if (*s< '0'|| *s>'9') return false;
        ++s;
    }
    return true;
}

//renvoie 1 si la fonction doit s'exécuter maintenant, 0 sinon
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