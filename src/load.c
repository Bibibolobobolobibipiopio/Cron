#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdbool.h>
#include <fcntl.h>      
#include "../include/util.h"


typedef enum{
	CMD_SI,
	CMD_SQ
}type;
typedef struct {
    uint64_t minutes;      
    uint32_t hours;        
    uint8_t daysofweek;
} timing;

typedef struct command {
    type type;   
    char **argv;
    uint16_t argc;
	struct command *sous_commandes;
} command;

typedef struct {
    uint64_t id;
    timing timing;               
    command cmd;
    char *times_exitcodes_path;
} task;

// se rappeler de free l'espace à la fin
//fonction pour lire le fichier timing
//pratiquement la mm que celle de Luane mais avec la struct timing
int load_timing(const char *path, timing *t){
	int fd; //descripteur pour le fichier timing
	uint64_t min;
	uint32_t hrs;
	uint8_t days;
	
	//sprintf(path,"tasks/%lu/timing",task_id);//chemin
	fd = open(path, O_RDONLY); 
	if(fd<0){
		return -1;
	}

	//lecture minutes sur 8 octets
	if(read(fd,&min,8) != 8){
		close(fd);
		return -1;
	}
	//lecture heures sur 4 octets
	if(read(fd,&hrs,4) != 4){
		close(fd);
		return -1;
	}
	//lecture jours sur 1 octet
	if(read(fd,&days,1)!=1){
		close(fd);
		return -1;
	}

	close(fd);

	//conversion big-endian en little-endian
	//int minutes = be64toh(min);
	//int hours = be32toh(hrs);
    //on pourra adapter selon la structure
    t-> minutes =  be64toh(min);
	t-> hours =be32toh(hrs);
	t-> daysofweek =days;
    // du coup on lit et on stocke dans t
	return 0;
}

int load_command(const char *dir, command *cmd)
{
    char path[256];

    // Lire le type
    sprintf(path, "%s/type", dir);
    FILE *f = fopen(path, "r");
    if (!f) return -1;

    char typebuf[16];
    if (!fgets(typebuf, sizeof(typebuf), f)) {
        fclose(f);
        return -1;
    }
    fclose(f);

    typebuf[strcspn(typebuf, "\n")] = 0;

    if (strcmp(typebuf, "SI") == 0) cmd->type = CMD_SI;
    else if (strcmp(typebuf, "SQ") == 0) cmd->type = CMD_SQ;
    else return -1;

    if (cmd->type == CMD_SI) {

        sprintf(path, "%s/argv", dir);
        int fd = open(path, O_RDONLY);
        if (fd < 0) return -1;

        char buffer[4096];
        ssize_t n = read(fd, buffer, sizeof(buffer)-1);
        close(fd);
        if (n <= 0) return -1;

        buffer[n] = 0;

        // Compter les arguments
        int argc = 1;
        for (int i = 0; i < n; i++)
            if (buffer[i] == '\n') argc++;

        cmd->argv = malloc(argc * sizeof(char *));
        cmd->argc = argc;

        int idx = 0;
        char *tok = strtok(buffer, "\n");
        while (tok) {
            cmd->argv[idx++] = strdup(tok);
            tok = strtok(NULL, "\n");
        }

        return 0;
    }

    else { 
        DIR *d = opendir(dir);
        if (!d) return -1;

        struct dirent *ent;
        int count = 0;

        // compter les sous-commandes
        while ((ent = readdir(d))) {
            if (ent->d_type == DT_DIR &&
                is_number(ent->d_name))
            {
                count++;
            }
        }
        closedir(d);

        cmd->argc = count;
        cmd->argv = NULL;      // pas utilisé pour SQ
        cmd->sous_commandes = malloc(sizeof(command) * count);

        // charger chaque sous-dossier
        d = opendir(dir);
        int index = 0;

        while ((ent = readdir(d))) {
            if (ent->d_type == DT_DIR &&
                is_number(ent->d_name))
            {
                char subpath[512];
				snprintf(subpath, sizeof(subpath), "%s/%s", dir, ent->d_name);


                if (load_command(subpath, &cmd->sous_commandes[index]) < 0) {
                    closedir(d);
                    return -1;
                }

                index++;
            }
        }

        closedir(d);
        return 0;
    }
}

int load_task(uint64_t id, task *task){
	char path[256];

	task->id=id;

	sprintf(path, "tasks/%lu/timing",id);
	if(load_timing(path, &task->timing)<0) return -1;

	sprintf(path, "tasks/%lu/cmd",id);
	if(load_command(path, &task->cmd)<0) return -1;

	sprintf(path, "tasks/%lu/times-exitcodes",id);
	task->times_exitcodes_path= strdup(path);
	// ici on charge la tache , on s'assure qu'il ya pas d'anomalie et 
	// on charge les donnnées en utilisant task
	return 0;
}
//pour tester 
void print_command(const command *cmd, int depth)
{
    // indentation
    for (int i = 0; i < depth; i++)
        printf("  ");

    if (cmd->type == CMD_SI) {
        printf("SI ");
        for (int i = 0; i < cmd->argc; i++)
            printf("[%s] ", cmd->argv[i]);
        printf("\n");
    }
    else { // SQ
        printf("SQ (%u subcommands)\n", cmd->argc);
        for (int i = 0; i < cmd->argc; i++)
            print_command(&cmd->sous_commandes[i], depth + 1);
    }
}
void print_task(const task *t)
{
    printf("TASK %lu\n", t->id);

    printf("  Timing:\n");
    printf("    minutes: %lu\n", t->timing.minutes);
    printf("    hours:   %u\n", t->timing.hours);
    printf("    days:    %u\n", t->timing.daysofweek);

    printf("  Command:\n");
    print_command(&t->cmd, 1);

    printf("  times-exitcodes path: %s\n", t->times_exitcodes_path);
}
int main(void)
{
    for (uint64_t id = 1; id <= 10; id++) {
        task t;
        if (load_task(id, &t) == 0) {
            printf("===========\n");
            print_task(&t);
        }
    }
    return 0;
}

