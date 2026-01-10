#ifndef TADMOR_H
#define TADMOR_H

#include <stdint.h>

typedef struct {
    int list; //-l
    int times; //-x
    int stdout; //-o  
    int stderr; //-e
    int terminate; //-q
    uint64_t taskid;
    char *pipes_dir;
}options;

options parse_args(int argc, char **argv);

#endif