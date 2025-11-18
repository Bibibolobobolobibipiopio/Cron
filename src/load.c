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
#include <dirent.h>
#include <errno.h>

#define TYPE_SI 0x5349
#define TYPE_SQ 0x5351

#define MAX_TASKS 1024

typedef struct {
    uint64_t minutes;
    uint32_t hours;
    uint8_t daysofweek;
} timing;

typedef struct command {
    uint16_t type;              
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

static task tasks[MAX_TASKS];
static size_t tasks_count=0;

static int read_uint16_be(const char *path, uint16_t *out){
    int fd = open(path, O_RDONLY);
    if(fd<0) return -1;

    uint16_t tmp;
    if(read(fd, &tmp,2)!=2){
        close(fd);
        return -1;
    }
    close(fd);

    *out= be16toh(tmp);
    return 0;
}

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

int load_argv(const char *path, command *cmd){
    int fd=open(path, O_RDONLY);
    if (fd<0)return -1;

    int ret=load_args(fd, cmd);
    close(fd);
    return ret;
}

int load_command(const char *dirpath, command *cmd) {
    char path[512];

    snprintf(path,sizeof(path),"%s/type",dirpath);
    uint16_t type;

    if (read_uint16_be(path, &type)<0) return -1;

    cmd->type = type;
    cmd->argv = NULL;
    cmd->sous_commandes = NULL;
    cmd->argc = 0;

    if (cmd->type == TYPE_SI) {
        // Commande simple
        snprintf(path,sizeof(path),"%s/argv",dirpath);
        return load_argv(path, cmd);
    }

    else if (cmd->type == TYPE_SQ) {
        DIR *d=opendir(dirpath);
        if(!d) return -1;
        struct dirent *ent;
        size_t count=0;

        while ((ent = readdir(d)) != NULL) {
        if (is_number(ent->d_name)) {
            count++;
        }
        }

        cmd->argc = count;
        cmd->sous_commandes = calloc(count, sizeof(command));
        rewinddir(d);

        size_t idx=0;

        while ((ent = readdir(d)) != NULL) {
        if (is_number(ent->d_name)) {
            snprintf(path, sizeof(path), "%s/%s", dirpath, ent->d_name);
            if (load_command(path, &cmd->sous_commandes[idx]) < 0) {
                closedir(d);
                return -1;
            }
            idx++;
        }
        }
        closedir(d);

        return 0;
    }
    return -1;
}

void add_task(const task *t){
    if (tasks_count >=MAX_TASKS){
        fprintf(stderr,"Erreur:tableau de tâches plein \n");
        return;
    }
    tasks[tasks_count]=*t;
    if(t->times_exitcodes_path){
        tasks[tasks_count].times_exitcodes_path=strdup((t->times_exitcodes_path));
    }
    tasks_count++;
}

int load_task(uint64_t id, task *task) {
    char path[256];
    task->id = id;

    snprintf(path, sizeof(path), "tasks/%lu/timing", id);
    if(load_timing(path, &task->timing) < 0) return -1;

    snprintf(path, sizeof(path), "tasks/%lu/cmd", id);
    if(load_command(path, &task->cmd) < 0) { return -1; }

    snprintf(path, sizeof(path), "tasks/%lu/times-exitcodes", id);
    task->times_exitcodes_path = strdup(path);

    return task->times_exitcodes_path ? 0 : -1;
}

int load_all_tasks(void){
    DIR *d = opendir("tasks");
    if (!d) return -1;

    struct dirent *ent;

    while ((ent = readdir(d)) != NULL) {
        if (!is_number(ent->d_name)){continue;}

        uint64_t id = strtoull(ent->d_name, NULL, 10);

        task t;
        if (load_task(id, &t) == 0) add_task(&t);
    }


    closedir(d);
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
    if (load_all_tasks() < 0) {
        printf("Erreur: impossible de charger les tâches.\n");
        return 1;
    }

    printf("=== TÂCHES CHARGÉES : %zu ===\n", tasks_count);

    for (size_t i = 0; i < tasks_count; i++) {
        printf("\n===========\n");
        print_task(&tasks[i]);
    }

    return 0;
}
