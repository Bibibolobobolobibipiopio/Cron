#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <stdint.h>
#include <unistd.h>
#include "types.h"
#include "request.h"

#define REQUEST "erraid-request-pipe"
#define REPLY "erraid-reply-pipe"

//struct pour les descripteurs de fichiers
typedef struct{
	int request_fd; //tube pour les requetes
	int reply_fd; //tube pour la reponse
	char *pipes; //repo pour les tubes
} communication_pipes;

communication_pipes *init_pipes(char *pipes_dir);
void free_pipes(communication_pipes *pipes);

int read_request(communication_pipes *pipes, request_t *request);
int send_reply(communication_pipes *pipes, uint16_t anstype, void *data, size_t data_len); //args qui correspondent au protocole
void send_reply_with_length(communication_pipes *pipes, uint16_t anstype, void *data, size_t data_len);

void signal_handlers(void);
ssize_t read_all(int fd, void *buf, size_t len);
ssize_t write_all(int fd, const void *buf, size_t len);

#endif
