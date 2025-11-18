#include "../include/util.h"
#include <ctype.h>
#include <string.h>

bool is_number(const char *s){
    if(!s || *s=='\0') return false;
    while(*s){
        if (*s < '0' || *s > '9') return false;
        ++s;
    }
    return true;
}
