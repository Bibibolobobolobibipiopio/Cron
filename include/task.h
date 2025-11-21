#ifndef TASK_H
#define TASK_H
#include <stdint.h>
#include "command.h"
#include "timing.h"

//structure représentant une tâche
struct task {
    uint64_t id ; 
    //struct timing t ; 
    struct command cmd ; //commande simple ou séquence de commandes
}; 

#endif