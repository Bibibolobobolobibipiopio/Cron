#include<stdint.h>
#include<unistd.h>
#include<stdio.h>   
#include<stdlib.h>

void list(void);
void create(void);
void combine(void);
void delete(void);
void times_exitcodes(void);
void print_stdout(void);
void print_stderr(void);
void terminate(void);

void list(void){
	printf("LIST\n");
}

void create(void){
	printf("CREATE\n");
}

void combine(void){
	printf("COMBINE\n");
}

void delete(void){
	printf("DELETE\n");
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
				delete();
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
	printf("test\n");

	execute(0x4342);
	while(1){ //le démon ne s'arrête jamais sauf si on lui demande	
		sleep(1);
	}
	return 0;
}