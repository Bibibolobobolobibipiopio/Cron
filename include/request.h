#ifndef REQUEST_H
#define REQUEST_H
#include <stdint.h>

//fonctions qui permettent de répondre aux requêtes du client
void list(void);
void create(void);
void combine(void);
void remove_task(void);
void times_exitcodes(void);
void print_stdout(void);
void print_stderr(uint64_t task_id);
void terminate(void);

#endif