#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <stdint.h>
#include <types.h>

#define REQUEST "erraid-request"
#define REPLY "erraid-reply"

//struct pour les descripteurs de fichiers
typedef struct{
	int request_fd;
	int reply_fd;
	char *pipes_dir;
} communication_t;

communication_t *init_pipes(char *pipes_dir);
void free_pipes(communication_t *pipes);

int read_request(communication_t *pipes, request_t *request);
int send_reply(communication_t *pipes, uint16_t anstype, void *data, size_t data_len);

void signal_handlers(void);

#endif
