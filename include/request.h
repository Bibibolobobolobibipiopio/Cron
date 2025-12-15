#ifndef REQUEST_H
#define REQUEST_H
#include <stdint.h>
//pour eviter le padding, pour une raison inconnue le task-id end up being enorme
typedef struct __attribute__((packed)) {
    uint16_t opcode;
    uint64_t task_id;
} request_t; //les requêtes envoyées par tadmor au démon

//fonctions qui permettent de répondre aux requêtes du client
void list(void);
void create(void);
void combine(void);
void remove_task(uint64_t task_id);
void times_exitcodes(uint64_t task_id);
void print_stdout(uint64_t task_id);
void print_stderr(uint64_t task_id);
void terminate(void);

#endif