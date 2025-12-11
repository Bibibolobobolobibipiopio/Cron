#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <endian.h>
#include <errno.h>

#include "communication.h"
#include "request.h"

// Ouvrir un pipe client
static int open_pipe_client(const char *path, int flags) {
    int fd = open(path, flags);
    if (fd < 0) {
        perror("open fifo");
        exit(EXIT_FAILURE);
    }
    return fd;
}

// Envoyer une requête
static void send_request(int req_fd, uint16_t opcode, uint64_t task_id) {
    request_t req;
    req.opcode = htons(opcode);
    req.task_id = htobe64(task_id);

    if (write(req_fd, &req, sizeof(req)) != sizeof(req)) {
        perror("write request");
        exit(EXIT_FAILURE);
    }
}

int read_all(int fd, const void *buf, size_t len){
    const uint8_t *p=buf;
    size_t left=len;
    while(left){
        ssize_t w=read(fd, p, left);
        if(w<0){
            if(errno ==EINTR) continue;
            return -1;
        }
        p+=w;
        left -=(size_t)w;
    }
    return len;
}
// Recevoir une réponse
static void receive_reply(int rep_fd) {
    uint16_t anstype;
    uint32_t len_be;
    ssize_t r;

    r = read_all(rep_fd, &anstype, sizeof(anstype));
    if (r <= 0) { perror("type lecture reponse"); exit(EXIT_FAILURE); }
    anstype = ntohs(anstype);

    r = read_all(rep_fd, &len_be, sizeof(len_be));
    if (r <= 0) { perror("longueur reponse lecture"); exit(EXIT_FAILURE); }
    uint32_t len = ntohl(len_be);

    char *buffer = malloc(len + 1);
    if (!buffer) { fprintf(stderr, "problème malloc \n"); exit(EXIT_FAILURE); }

    r = read_all(rep_fd, buffer, len);
    if (r < 0) { perror("erreur réponse"); free(buffer); exit(EXIT_FAILURE); }

    buffer[len] = '\0';
    printf("%s", buffer);
    free(buffer);
}

// Usage
static void usage(const char *prog) {
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s LS\n", prog);
    fprintf(stderr, "  %s SO <task_id>\n", prog);
    fprintf(stderr, "  %s SE <task_id>\n", prog);
    fprintf(stderr, "  %s TX <task_id>\n", prog);
    fprintf(stderr, "  %s TM\n", prog);
    exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
    if (argc < 2) usage(argv[0]);

    uint16_t opcode;
    uint64_t id = 0;

    if (strcmp(argv[1], "LS") == 0) {
        opcode = 0x4c53; // LIST
        if (argc != 2) usage(argv[0]);
    } else if (strcmp(argv[1], "SO") == 0) {
        if (argc != 3) usage(argv[0]);
        opcode = 0x534f; // STDOUT
        id = strtoull(argv[2], NULL, 10);
    } else if (strcmp(argv[1], "SE") == 0) {
        if (argc != 3) usage(argv[0]);
        opcode = 0x5345; // STDERR
        id = strtoull(argv[2], NULL, 10);
    } else if (strcmp(argv[1], "TX") == 0) {
        if (argc != 3) usage(argv[0]);
        opcode = 0x5458; // TIMES_EXITCODES
        id = strtoull(argv[2], NULL, 10);
    } else if (strcmp(argv[1], "TM") == 0) {
        if (argc != 2) usage(argv[0]);
        opcode = 0x4b49; // TERMINATE
    } else {
        usage(argv[0]);
    }

    // utiliser les FIFO définis dans communication.h
    char req_path[256], rep_path[256];
    snprintf(req_path, sizeof(req_path), "%s/%s", "./pipes", REQUEST);
    snprintf(rep_path, sizeof(rep_path), "%s/%s", "./pipes", REPLY);

    int rep_fd = open_pipe_client(rep_path, O_RDWR);
    int req_fd = open_pipe_client(req_path, O_WRONLY);


    send_request(req_fd, opcode, id);
    receive_reply(rep_fd);

    close(req_fd);
    close(rep_fd);
    return 0;
}
