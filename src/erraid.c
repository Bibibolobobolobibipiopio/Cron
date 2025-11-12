#include <stdint.h>
#include <unistd.h>
#include <stdio.h>   
#include <stdlib.h>
#include <endian.h>
#include <fcntl.h>

#include <request.h>

//fonction pour lire le fichier timing
int read_timing(uint64_t task_id, uint64_t *minutes, uint32_t *hours, uint8_t *daysofweek){
	char path[100]; //pour sotcker le chemin du fichier
	int fd; //descripteur pour le fichier timing
	uint64_t min;
	uint32_t hrs;
	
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
	if(read(fd,daysofweek,1)!=1){
		close(fd);
		return -1;
	}

	close(fd);

	//conversion big-endian en little-endian
	*minutes = be64toh(min);
	*hours = be32toh(hrs);

	return 0;
}

//fonction pour lire les fichiers times-exitcodes
int read_times_exitcodes(uint64_t task_id){
	char path[100];
	int fd; //descripteur pour le fichier times-exitcodes
	uint32_t nb_runs; //nombre d'exécutions en big-endian
	sprintf(path, "tasks/%lu/times_exitcodes",task_id);

	fd = open(path,O_RDONLY);
	if(fd<0){
		printf("tâche jamais exécutée\n");
		return -1;
	}

	//lecture nb d'exécutions
	if(read(fd,&nb_runs,4)!=4){ //exeécution sur 4 octets
		close(fd);
		return -1;
	}
	int count = be32toh(nb_runs); //concersion
	printf("nombre d'exécutions : %d",count);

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

void remove_task(void){
	printf("REMOVE_TASK\n");
}

void times_exitcodes(void){
	printf("TIMES_EXITCODES\n");
}

void print_stdout(void){
	printf("STDOUT\n");
}

void print_stderr(void){
	printf("STDERR\n");
}

void terminate(void){
	printf("TERMINATE\n");
}

void execute(uint16_t opcode){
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
				remove_task();
				break;
			case 0x5458://('TX') : TIMES_EXITCODES -- lister l'heure d'exécution et la valeur de retour de toutes les exécutions précédentes d'une tâche
				times_exitcodes();
				break;
			case 0x534f://('SO') : STDOUT -- afficher la sortie standard de la dernière exécution complète d'une tâche
				print_stdout();
				break;
			case 0x5345://('SE') : STDERR -- afficher la sortie erreur standard de la dernière exécution complète d'une tâche
				print_stderr();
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
	printf("----------------test read_timing----------------\n");
    uint64_t min;
    uint32_t hrs;
    uint8_t days;
    
    if(read_timing(0, &min, &hrs, &days) ==0){
        printf("task 0\n");
        printf("minutes: %lx\n",min);
        printf("heures: %x\n",hrs);
        printf("jours: %x\n",days);
    }

	//execute(0x4342);
	while(1){ //le démon ne s'arrête jamais sauf si on lui demande	
		sleep(1);
	}
	return 0;
}