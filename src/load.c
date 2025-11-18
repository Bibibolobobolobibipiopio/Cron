#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <stdbool.h>
#include <endian.h>
#include "../include/util.h"
#define TYPE_SI 0x5349
#define TYPE_SQ 0x5351

typedef struct {
    uint64_t minutes;
    uint32_t hours;
    uint8_t daysofweek;
} timing;

typedef struct command {
    uint16_t type;              // <-- IMPORTANT : plus de enum
    char **argv;
    uint32_t argc;
    struct command *sous_commandes;
} command;

typedef struct {
    uint64_t id;
    timing timing;
    command cmd;
    char *times_exitcodes_path;
} task;

int load_timing(const char *path, timing *t) {
    int fd = open(path, O_RDONLY);
    if(fd < 0) return -1;
    uint64_t min;
    uint32_t hrs;
    uint8_t days;
    if(read(fd, &min, 8) != 8) { close(fd); return -1; }
    if(read(fd, &hrs, 4) != 4) { close(fd); return -1; }
    if(read(fd, &days, 1) != 1) { close(fd); return -1; }
    close(fd);
    t->minutes = be64toh(min);
    t->hours = be32toh(hrs);
    t->daysofweek = days;
    return 0;
}

char *load_string(int fd, uint32_t *out_len) {
    uint32_t len_be;
    if(read(fd, &len_be, 4) != 4) return NULL;
    uint32_t len = be32toh(len_be);
    if(len == 0) return NULL;
    char *buf = malloc(len + 1);
    if(!buf) return NULL;
    if(read(fd, buf, len) != (ssize_t)len) {
        free(buf);
        return NULL;
    }
    buf[len] = '\0';
    if(out_len) *out_len = len;
    return buf;
}

int load_args(int fd, command *cmd) {
    uint32_t argc_be;
    if(read(fd, &argc_be, 4) != 4) return -1;
    cmd->argc = be32toh(argc_be);
    if(cmd->argc < 1) return -1;
    cmd->argv = malloc(sizeof(char*) * cmd->argc);
    if(!cmd->argv) return -1;
    for(uint32_t i = 0; i < cmd->argc; i++) {
        uint32_t len;
        char *s = load_string(fd, &len);
        if(!s) return -1;
        cmd->argv[i] = s;
    }
    return 0;
}

int load_command(int fd, command *cmd) {
    uint16_t type_be;
    if (read(fd, &type_be, 2) != 2) return -1;

    cmd->type = be16toh(type_be);
    cmd->argv = NULL;
    cmd->sous_commandes = NULL;
    cmd->argc = 0;

    if (cmd->type == TYPE_SI) {
        // Commande simple
        return load_args(fd, cmd);
    }

    else if (cmd->type == TYPE_SQ) {
        // Commande composée
        uint32_t nb_cmd_be;
        if (read(fd, &nb_cmd_be, 4) != 4) return -1;

        uint32_t nb = be32toh(nb_cmd_be);
        cmd->argc = nb;

        cmd->sous_commandes = calloc(nb, sizeof(command));
        if (!cmd->sous_commandes) return -1;

        for (uint32_t i = 0; i < nb; i++) {
            if (load_command(fd, &cmd->sous_commandes[i]) < 0)
                return -1;
        }
        return 0;
    }
    return -1;
}


int load_task(uint64_t id, task *task) {
    char path[256];
    task->id = id;
    snprintf(path, sizeof(path), "tasks/%lu/timing", id);
    if(load_timing(path, &task->timing) < 0) return -1;
    snprintf(path, sizeof(path), "tasks/%lu/cmd", id);
    int fd = open(path, O_RDONLY);
    if(fd < 0) return -1;
    if(load_command(fd, &task->cmd) < 0) { close(fd); return -1; }
    close(fd);
    snprintf(path, sizeof(path), "tasks/%lu/times-exitcodes", id);
    task->times_exitcodes_path = strdup(path);
    if(!task->times_exitcodes_path) return -1;
    return 0;
}

void print_bytes(const char *buf, uint32_t len) {
    for(uint32_t i = 0; i < len; i++) {
        unsigned char c = buf[i];
        if(c >= 32 && c <= 126)
            printf("%c", c);
        else
            printf(".");
    }
}

void print_command(const command *cmd, int depth) {
    for(int i = 0; i < depth; i++) printf("  ");
    if(cmd->type == TYPE_SI) {
        printf("SI ");
        for(uint32_t i = 0; i < cmd->argc; i++) {
            printf("[");
            print_bytes(cmd->argv[i], strlen(cmd->argv[i]));
            printf("] ");
        }
        printf("\n");
    } else if(cmd->type == TYPE_SQ) {
        printf("SQ (%u subcommands)\n", cmd->argc);
        for(uint32_t i = 0; i < cmd->argc; i++)
            print_command(&cmd->sous_commandes[i], depth + 1);
    } else {
        printf("Erreur\n");
    }
}

void print_task(const task *t) {
    printf("TASK %lu\n", t->id);
    printf("  Timing:\n");
    printf("    minutes: %lu\n", t->timing.minutes);
    printf("    hours:   %u\n", t->timing.hours);
    printf("    days:    %u\n", t->timing.daysofweek);
    printf("  Command:\n");
    print_command(&t->cmd, 1);
    printf("  times-exitcodes path: %s\n", t->times_exitcodes_path);
}

int main(void) {
    for(uint64_t id = 0; id <= 10; id++) {
        task t;
        if(load_task(id, &t) == 0) {
            printf("===========\n");
            print_task(&t);
        }
    }
    return 0;
}
