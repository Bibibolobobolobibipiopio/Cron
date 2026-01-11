#ifndef TADMOR_H
#define TADMOR_H

#include <stdint.h>
#include <types.h>

typedef struct {
    int list; //-l
    int times; //-x
    int stdout; //-o  
    int stderr; //-e
    int terminate; //-q
    int create; //-c
    int remove; //-r

    int combine; //-s

    timing_type timing;
    
    char **cmd_argv; //la cmd et ses args
    int cmd_argc; //nb d'elem dans la cmd

    int combine_argc;
    uint64_t *combine_taskids;

    uint64_t taskid;
    char *pipes_dir;
} options;

options parse_args(int argc, char **argv);

#endif