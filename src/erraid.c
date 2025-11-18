#include <stdint.h>
#include <unistd.h>
#include <stdio.h>   
#include <stdlib.h>
#include <endian.h>
#include <fcntl.h>
#include <time.h>
#include <string.h>
#include <sys/stat.h>

#include <request.h>
#include <util.h>
#include <task.h>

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

	//lecture chaque exécution
	for(int i =0; i<count; i++){
		int64_t time_bigendian; //lire le champ TIME
		uint16_t exitcode_bigendian; //lire le champ EXITCODE

		//lecture des octets correspondant à chaque champ
		if(read(fd,&time_bigendian,8) != 8){
			close(fd);
			return -1;
		}

		if(read(fd,&exitcode_bigendian, 2) !=2){
			close(fd);
			return -1;
		}

		//conversions
		int64_t time = be64toh(time_bigendian);
		uint16_t exitcode = be16toh(exitcode_bigendian);

		//conversion en date lisible
        if(time>0){
            char* date =ctime((time_t*)&time);
            if(date){
            	printf("date : %s", date);
            }
        }

		if(exitcode == 0xFFFF){
			printf("erreur\n");
		}else{
			printf("sortie\n");
		}
	}
	close(fd);

	return 0;
}

void list(void){
	printf("LIST\n");
}

void create(void){
	printf("CREATE\n");
}

void combine(void){
	printf("COMBINE\n");
}

void remove_task(uint64_t task_id){
	printf("REMOVE_TASK\n");
}

void times_exitcodes(uint64_t task_id){
	printf("TIMES_EXITCODES\n");
}

void print_stdout(uint64_t task_id){
	printf("STDOUT\n");
	char path[100]; 
	sprintf(path,"tasks/%lu/stdout", task_id); //on met dans path le chemin du fichier stdout de la tâche
	
	int fd = open(path, O_RDONLY); //descripteur pour le fichier stdout
	if(fd < 0){
		printf("Erreur lors de l'ouverture du fichier %s\n", path);
		return; 
	}

	//Lire la taille du fichier
	off_t size = lseek(fd,0,SEEK_END);
	lseek(fd,0,SEEK_SET);//on remet le curseur au début du fichier

	if(size == 0){
		printf("Erreur : le fichier est vide\n");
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
	buffer[size] = '\0'; //pour ajoueter un caractère de fin de chaîne 
	printf("%s", buffer); //on affiche le contenu du fichier
	free(buffer); 
	close(fd); 

}

void print_stderr(uint64_t task_id){
	printf("STDERR\n");
	char path[100]; 
	sprintf(path,"tasks/%lu/stderr", task_id); //on met dans path le chemin du fichier stdout de la tâche
	
	int fd = open(path, O_RDONLY); //descripteur pour le fichier stderr
	if(fd < 0){
		printf("Erreur lors de l'ouverture du fichier %s\n", path);
		return; 
	}

	//Lire la taille du fichier
	off_t size = lseek(fd,0,SEEK_END);
	lseek(fd,0,SEEK_SET);//on remet le curseur au début du fichier

	if(size == 0){
		printf("Erreur : le fichier est vide\n");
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
	buffer[size] = '\0'; //pour ajoueter un caractère de fin de chaîne 
	printf("%s", buffer); //on affiche le contenu du fichier
	free(buffer); 
	close(fd);

}

void terminate(void){
	printf("TERMINATE\n");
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
				printf("Requête invalide\n");
				break;
		}
}

int main(){
	task_type test_task;
    
    //tache fake a exécuter à 13h22
    test_task.id = 1;
    test_task.timing.minutes = (1ULL <<22);//minutes = 22
    test_task.timing.hours = (1U <<13);//heure = 13
    test_task.timing.daysofweek = 0x7F; //tous les jorus
    test_task.cmd = NULL;
    
    //on fait comme si il était 13h22
    struct tm test_time = {0};
    test_time.tm_min =22;
    test_time.tm_hour =13;
    test_time.tm_wday =1;//lundi
    
    int res = to_run_or_not_to_run(&test_task, &test_time);
    printf("to_run_or_not_to_run fake: %d\n", res);
    
    //test avec la vraie heure
    time_t now = time(NULL);
    struct tm *current_time = localtime(&now);
    int res_now = to_run_or_not_to_run(&test_task, current_time);
    printf("to_run_or_not_to_run true : %d\n", res_now);

	while(1){ //le démon ne s'arrête jamais sauf si on lui demande	
		request_t req ; //une requête 
		ssize_t n = read(STDIN_FILENO, &req, sizeof(request_t)); //on lit la requête envoyée par tadmor
		if(n == sizeof(request_t)){
			//on convertit en little-endian
			uint16_t opcode = be16toh(req.opcode); 
        	uint64_t task_id = be64toh(req.task_id);
			execute(opcode, task_id);
			execute(0x5345,1); //test de la fonction print_stderr -> Affiche "Erreur : division par zéro"
			execute(0x534f,1); //test de la fonction print_stdout -> Affiche "Bonjour tout le monde : task 1"		
		}
		
		sleep(60);
	}
	return 0;
}