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

#include "util.h"  

typedef struct{}timing;
typedef struct{}command;
typedef struct{}task;
// se rappeler de free l'espace à la fin
//fonction pour lire le fichier timing
//pratiquement la mm que celle de Luane mais avec la struct timing
int load_timing(const char *path, timing &t){
	char path[100]; //pour sotcker le chemin du fichier
	int fd; //descripteur pour le fichier timing
	uint64_t min;
	uint32_t hrs;
	uint16_t days;
	
	sprintf(path,"tasks/%lu/timing",task_id);//chemin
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
	t-> dayssofweek =be32toh(days);
    // du coup on lit et on stocke dans t
	return 0;
}

int load_command(const char path, command &cmd){
	// ici on s'occupe de charger les infos relatives à la commandes:

	char path[256];
	int fd;
	//-Le type (SI ou autre)
	sprintf(path,"%s/type",dir);
	fd=open(path,O_RDONLY);

	uint16_t type;
	if(read(fd,&type,2)!=2){
		close(fd);
		return -1;
	}

	close(fd);

	cmd->type=be16toh(type);

	//on copie l'intégralité de argv sur un buffer
	sprintf(path,"%s/argv",dir);
	fd=open(path,O_RDONLY);
	if(fd<0) return -1;
	
	char bufffer[4096];
	ssize_t n=read(fd,buffer,sizeof(buffer)-1);
	close(fd);

	if(n<=0) return -1;

	buffer[n]='\0';
	//on compte le nombre d'args sachant qu'ils sont sep par un retour à la ligne
	uint16_t argc=1;
	for(int i=0;i<n;i++){
		if(buffer[i]=='\n'){
			argc++;
		}
	}

	//On fait un tab en conséquence
	cmd-> argv=malloc(argc*sizeof(char*));

	//On copie les infos
	uint16_t idx=0;
	char *token=strtok(buffer, "\n");
	while(token){
		cmd->argv[idx++]=strdup(token);
		token=strtok(NULL,"\n");
	}

	return 0;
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