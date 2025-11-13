#include<stdint.h>
#include<unistd.h>
#include<stdio.h>   
#include<stdlib.h>
#include <endian.h>
#include <fcntl.h>
#include <string.h>

#include "request.h"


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
	printf("test\n");

	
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
		
		sleep(1);
	}
	return 0;
}