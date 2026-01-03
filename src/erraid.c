#include <stdint.h>
#include <unistd.h>
#include <stdio.h>   
#include <stdlib.h>
#include <endian.h>
#include <fcntl.h>
#include <time.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pwd.h>
#include <arpa/inet.h>


#include "request.h"
#include "util.h"
#include "exec.h"
#include "types.h"
#include <communication.h>

static char *run_dir = NULL; //répertoire d'exécution qui sert à construire le chemin des tubes
static communication_pipes *pipes = NULL;

char *default_dir(){
    static char path[256];
    const char *user = getenv("USER");
    
    if(user == NULL){
        struct passwd *pw = getpwuid(getuid());
        user =pw->pw_name;
    }
    
    snprintf(path, sizeof(path), "/tmp/%s/erraid/pipes", user);
    return path;
}


//fonction pour lire le fichier timing
int read_timing(uint64_t task_id){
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
	int minutes = be64toh(min);
	int hours = be32toh(hrs);

	printf("minutes : %u\n heures : %u\n jour : %u\n", minutes,hours,days);

	return 0;
}

//fonction pour lire les fichiers times-exitcodes
int read_times_exitcodes(uint64_t task_id){
	char path[100];
	int fd; //descripteur pour le fichier times-exitcodes
	sprintf(path, "tasks/%lu/times-exitcodes",task_id);

	fd = open(path,O_RDONLY);
	if(fd<0){
		write_all(pipes->reply_fd, "ERNF", 4);
        close(pipes->reply_fd);
        pipes->reply_fd = -1;
        close(fd);
		printf("tâche jamais exécutée\n");
		return -1;
	}

	//récupérer taille fichier
	struct stat st;
	fstat(fd,&st);
	off_t size=st.st_size;

	printf("taille du fichier %lu\n",size);

	//calculer le nombre d'exécutions (10 octets par exécutrion)
	int count = size/10;
	printf("nb d'exécutions détectées : %d\n",count);

	if(count==0){
		close(fd);
		return -1;
	}
    char *dates=malloc(count*10);
	
	uint32_t count_be = htole32(count);
	uint32_t zero = 0;

	// memcpy(dates, &count_be, 4);
	// memcpy(dates + 4, &zero, 4);
	int pos_dates=0;
	if(!dates){
		perror("malloc date");
		close(fd);
		return -1;
	}

	//lecture chaque exécution
	for(int i =0; i<count; i++){
		int64_t time_bigendian; //lire le champ TIME
		uint16_t exitcode_bigendian; //lire le champ EXITCODE

		//lecture des octets correspondant à chaque champ
		if(read(fd,&time_bigendian,8) != 8){
			close(fd);
			free(dates);
			return -1;
		}

		if(read(fd,&exitcode_bigendian, 2) !=2){
			close(fd);
			free(dates);
			return -1;
		}
		memcpy(dates+i*10+8,&exitcode_bigendian,2);
		// //conversions
		//uint16_t exitcode = be16toh(exitcode_bigendian);

		// //conversion en date lisible
        // if(time>0){
        //     char* date =ctime((time_t*)&time);
        //     if(date){
		// 		size_t len= strlen(date);
        //     	if(len > 0 && date[len-1] == '\n') date[len-1] = '\0';

        //         // Construire la ligne à envoyer
        //        pos_dates += snprintf(dates+pos_dates, count*64 - pos_dates, "date : %s | %s\n", date, exitcode==0xFFFF ? "erreur" : "sortie");
        //     }
        // }
		int64_t time = be64toh(time_bigendian);
		memcpy(dates+i*10,&time,8);
		// if(exitcode == 0xFFFF){
		// 	printf("erreur\n");
		// }else{
		// 	printf("sortie\n");
		// }
	}
	if(pipes){
		write_all(pipes->reply_fd, "OK", 2);
		write_all(pipes->reply_fd, &count_be, 4);
		write_all(pipes->reply_fd, &zero, 4);
		write_all(pipes->reply_fd, dates	, count * 10);
		close(pipes->reply_fd);
		pipes->reply_fd = -1;
    }
	

	free(dates);
	close(fd);

	return 0;
}

int read_text_file(const char *path, char *buf, size_t size){
	int fd = open(path, O_RDONLY);	
	if(fd < 0){
		return -1;
	}	

	ssize_t r = read(fd, buf, size -1);
	close(fd);
	if(r < 0){
		return -1;
	}
	buf[r] = '\0'; //fin de la chaîne

	if(r > 0 && buf[r - 1] == '\n'){
		buf[r - 1] = '\0'; //supprimer le saut de ligne final
	}
	return 0;
}

size_t calculate_command_size(command_type *cmd) {
    size_t size = 4; // type 4 bytes
    if (cmd->type == 0x5349) {
        size += 4; // argc_le
        for (uint32_t i = 0; i < cmd->argc; i++) {
            if (cmd->argv && cmd->argv[i]) {
                size += 4 + strlen(cmd->argv[i]); // len_le + string
            }
        }
    } else if (cmd->type == 0x5351) {
        size += 4; // nbcmds_be
        for (uint32_t i = 0; i < cmd->argc; i++) {
            size += calculate_command_size(&cmd->sous_commandes[i]);
        }
    }
    return size;
}

void append_command(char *buffer, size_t *pos, command_type *cmd) {
    char type_str[4] = {0};
    if (cmd->type == 0x5349) {
        memcpy(type_str, "SI", 2);
    } else if (cmd->type == 0x5351) {
        memcpy(type_str, "SQ", 2);
    } else {
        memcpy(type_str, "??", 2);
    }
    memcpy(buffer + *pos, type_str, 4);
    *pos += 4;

    if (cmd->type == 0x5349) { // simple
        uint32_t argc_le = htole32(cmd->argc);
        memcpy(buffer + *pos, &argc_le, 4);
        *pos += 4;
        for (uint32_t i = 0; i < cmd->argc; i++) {
            if (cmd->argv && cmd->argv[i]) {
                uint32_t len_le = htole32(strlen(cmd->argv[i]));
                memcpy(buffer + *pos, &len_le, 4);
                *pos += 4;
                memcpy(buffer + *pos, cmd->argv[i], strlen(cmd->argv[i]));
                *pos += strlen(cmd->argv[i]);
            }
        }
    } else if (cmd->type == 0x5351) { // sequence
        uint32_t nbcmds_be = htobe32(cmd->argc);
        memcpy(buffer + *pos, &nbcmds_be, 4);
        *pos += 4;
        for (uint32_t i = 0; i < cmd->argc; i++) {
            append_command(buffer, pos, &cmd->sous_commandes[i]);
        }
    }
}

void list(void) {
    if (tasks_count == 0) {
        send_reply(pipes, 0x4f4b /*OK*/, NULL, 0);
        return;
    }

    // Calculer la taille totale du buffer
    size_t total_size = 4; // num_tasks_le
    for (size_t i = 0; i < tasks_count; i++) {
        task_type *task = &tasks[i];
        total_size += 8 + 4 + 8 + 4 + 1; // id_le, type_be, minutes_le, hours_le, daysofweek
        total_size += calculate_command_size(&task->cmd);
    }

    // Allouer le buffer
    char *buffer = malloc(total_size);
    if (!buffer) {
        perror("malloc buffer list");
        return;
    }
    size_t pos = 0;

    // num_tasks
    uint32_t num_tasks_le = htole32(tasks_count);
    memcpy(buffer + pos, &num_tasks_le, 4);
    pos += 4;

    // Pour chaque tâche
    for (size_t i = 0; i < tasks_count; i++) {
        task_type *task = &tasks[i];

        // id
        uint64_t id_le = htole64(task->id);
        memcpy(buffer + pos, &id_le, 8);
        pos += 8;

        // type
        char type_str[4] = {0};
        if (task->cmd.type == 0x5349) {
            memcpy(type_str, "SI", 2);
        } else if (task->cmd.type == 0x5351) {
            memcpy(type_str, "SQ", 2);
        } else {
            memcpy(type_str, "??", 2);
        }
        memcpy(buffer + pos, type_str, 4);
        pos += 4;

        // minutes
        uint64_t minutes_le = htole64(task->timing.minutes);
        memcpy(buffer + pos, &minutes_le, 8);
        pos += 8;

        // hours
        uint32_t hours_le = htole32(task->timing.hours);
        memcpy(buffer + pos, &hours_le, 4);
        pos += 4;

        // daysofweek
        memcpy(buffer + pos, &task->timing.daysofweek, 1);
        pos += 1;

        // Command data
        append_command(buffer, &pos, &task->cmd);
    }

    // Envoyer
    send_reply(pipes, 0x4f4b /*OK*/, buffer, pos);
    free(buffer);
}
void create(void){
	printf("CREATE\n");
}

void combine(void){
	printf("COMBINE\n");
}

void remove_task(uint64_t task_id){
	//printf("Suppression de la tâche\n", task_id);
	printf("REMOVE_TASK\n");
}

void times_exitcodes(uint64_t task_id){
	printf("TIMES_EXITCODES\n");
	read_times_exitcodes(task_id);
}

void print_stdout(uint64_t task_id){
	printf("STDOUT\n");
	char path[128]; 
	sprintf(path,"tasks/%lu/stdout", task_id); //on met dans path le chemin du fichier stdout de la tâche
	
	int fd = open(path, O_RDONLY); //descripteur pour le fichier stdout
	if(fd < 0){
        write_all(pipes->reply_fd, "ERNR", 4);
        close(pipes->reply_fd);
        pipes->reply_fd = -1;
        return; 
    }

	//Lire la taille du fichier
	size_t size = lseek(fd,0,SEEK_END);
	lseek(fd,0,SEEK_SET);//on remet le curseur au début du fichier

	if(size == 0){
        write_all(pipes->reply_fd, "ERNF", 4);
        close(pipes->reply_fd);
        pipes->reply_fd = -1;
        close(fd);
        return;
    }

	//Lire le contenu du fichier
	char *buffer = malloc(size + 1);
	if(buffer == NULL){
		printf("Erreur d'allocation mémoire\n");
		close(fd);
		return; 
	}

	read(fd, buffer, size); 
	buffer[size] = 'test\0'; //pour ajoueter un caractère de fin de chaîne 
	send_reply(pipes, 0x4F4B /*OK*/, buffer, size);
	free(buffer); 
	close(fd); 

}

void print_stderr(uint64_t task_id){
	printf("STDERR\n");
	char path[100]; 
	sprintf(path,"tasks/%lu/stderr", task_id); //on met dans path le chemin du fichier stdout de la tâche
	
	int fd = open(path, O_RDONLY); //descripteur pour le fichier stderr
	if(fd < 0){
        write_all(pipes->reply_fd, "ERNR", 4);
        close(pipes->reply_fd);
        pipes->reply_fd = -1;
        return; 
    }

	//Lire la taille du fichier
	off_t size = lseek(fd,0,SEEK_END);
	lseek(fd,0,SEEK_SET);//on remet le curseur au début du fichier

	if(size == 0){
        write_all(pipes->reply_fd, "ERNF", 4);
        close(pipes->reply_fd);
        pipes->reply_fd = -1;
        close(fd);
        return;
    }

	//Lire le contenu du fichier
	char *buffer = malloc(size + 1);
	if(buffer == NULL){
		const char *err="Erreur d'allocation mémoire\n";
		send_reply(pipes, 0x4552 /*ER*/, (void*)err, strlen(err));
		close(fd);
		return; 
	}

	size_t n=read(fd, buffer, size);
	if(n == 0){
		const char *err="Erreur de lecture du file\n";
		send_reply(pipes, 0x4552 /*ER*/, (void*)err, strlen(err));
		free(buffer);
		close(fd);
		return; 
	}
	buffer[size] = '\0'; //pour ajoueter un caractère de fin de chaîne 
	send_reply(pipes, 0x4F4B /*OK*/, buffer, size);//on affiche le contenu du fichier
	free(buffer); 
	close(fd);

}

void terminate(void){
	send_reply(pipes, 0x4F4B /*OK*/, NULL, 0);
	free_pipes(pipes);
	exit(0);
}

void execute(uint16_t opcode, uint64_t task_id){
	//on appelle la bonne fonction selon la requête de tadmor
	switch(opcode){
			case 0x4c53://('LS') : LIST -- lister toutes les tâches
				list();
				break;
			case 0x4352://('CR') : CREATE -- créer une nouvelle tâche simple
				create();
				break;
			case 0x4342://('CB') : COMBINE -- créer une nouvelle tâche par combinaison de tâches préexistantes
				combine();
				break;
			case 0x524d://('RM') : REMOVE -- supprimer une tâche
				remove_task(task_id);
				break;
			case 0x5458://('TX') : TIMES_EXITCODES -- lister l'heure d'exécution et la valeur de retour de toutes les exécutions précédentes d'une tâche
				times_exitcodes(task_id);
				break;
			case 0x534f://('SO') : STDOUT -- afficher la sortie standard de la dernière exécution complète d'une tâche
				print_stdout(task_id);
				break;
			case 0x5345://('SE') : STDERR -- afficher la sortie erreur standard de la dernière exécution complète d'une tâche
				print_stderr(task_id);
				break;
			case 0x4b49://('TM') : TERMINATE -- terminer le démon
				terminate();
				break;
			default:
				//printf("Requête invalide\n");
				if (pipes) {
					const char *err = "Requête invalide\n";
				    printf("opcode: 0x%04X\n", opcode);

					send_reply(pipes, 0x4552, err, strlen(err));
				}
				break;
		}
}

int main(int argc, char *argv[]){
	int opt; 
	while((opt = getopt(argc, argv, "r:")) != -1){  
		if(opt == 'r'){ //r : répertoire d'exécution
			run_dir = strdup(optarg);
		}
	}
	//char *pipes_dir = default_dir();
	//printf("chemin pipes: %s\n", pipes_dir);
	//initialiser la communication
	//pipes = init_pipes("./pipes");
	char pipe_path[256];
	if(run_dir){
		snprintf(pipe_path, sizeof(pipe_path), "%s/pipes", run_dir);
	}else{
		snprintf(pipe_path, sizeof(pipe_path), "%s", default_dir());
	}

	pipes = init_pipes(pipe_path);

	if(!pipes){
		fprintf(stderr, "Erreur init pipes\n");
		exit(EXIT_FAILURE);
	}


	//chargement toutes les taches de l'arborescence
	load_all_tasks(); //ça récupère tasks[] et nb_tasks
	printf("tâches chargées : %zu\n", tasks_count);

	//list();

	printf("DÉMON LANCÉ\n");
	while(1){ //le démon ne s'arrête jamais sauf si on lui demande	
		time_t now = time(NULL);
		struct tm *current = localtime(&now);
		request_t request;
		int r = read_request(pipes, &request); //lecture requête depuis le tube de requêtes

		if(r == 1){
			execute(request.opcode, request.task_id); //exécution de la requête
		}

		
		//pour chaque task chargée
		for(size_t i=0; i<tasks_count; i++){
			if(to_run_or_not_to_run(&tasks[i], current)){ //vérifie si la task doit s'exécuter
				//si oui on l'exécute
				pid_t pid = fork();
				if(pid==0){//l'enfant exécute la tache tandis que le parent continue la boucle
					uint16_t res = run_task(&tasks[i]);
					_exit(res);
				}
				
			}
		}
		cooldown();
	}
	return 0;
}
