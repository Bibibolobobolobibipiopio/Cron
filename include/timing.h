#ifndef TIMING_H
#define TIMING_H
#include<stdint.h>

//Structure représentant les informations de timing d'une tâche
struct timing {
    uint64_t minutes ; 
    uint32_t hours ; 
    uint8_t days ; 
}; 

#endif 