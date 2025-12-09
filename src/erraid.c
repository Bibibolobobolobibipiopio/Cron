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

#include <request.h>
#include <util.h>
#include <exec.h>
#include <types.h>
#include <communication.h>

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

void list(communication_pipes *pipes){
	DIR *dirp;
	struct dirent *entry; //stocker entrées du répertoire
	char **tab_id = NULL; //tab pour les noms des réportoires
	size_t count = 0; //nb d'id dans le répertoire
	char buffer[] = "OK";
	size_t len = strlen(buffer);

	dirp = opendir("tasks");

	if(dirp == NULL){
		printf("impossiblme d'ouvrir tasks");
		perror("opendir");
		return;
	}

	//parcours de tasks
	while ((entry=readdir(dirp))){
    	if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0){
    		continue;
    	}

    	if(is_number(entry->d_name)){
    		tab_id = realloc(tab_id,sizeof(char*) * (count+1)); //ajout de l'id au tab

    		if(tab_id == NULL){
    			perror("realloc");
    			closedir(dirp);
    			return;
    		}

    		tab_id[count] = strdup(entry->d_name); //copie du nom de l'id dans le tab
    		count++;
    	}
    }
    closedir(dirp);

    if(count ==0){
    	printf("Aucune tâche trouvée");
    	return;
    }

    qsort(tab_id,count,sizeof(char*), comparer_string);

    for(size_t i = 0;i<count; i++){
    	char path[256];
    	uint16_t type;

    	snprintf(path,sizeof(path), "tasks/%s/cmd/type",tab_id[i]);

    	if(read_uint16_be(path, &type)==0){
    		char *str;
	    	switch(type){
	    		case 0x5349:
	    			str = "simple";
	    			break;
	    		case 0x5351:
	    			str= "sequence";
	    			break;
	    		default:
	    			str="mystere";
	    			break;
	    	}

	    		printf("%s %s\n", tab_id[i],str);
    		}
    	free(tab_id[i]);
    }

    if(tab_id){
    	free(tab_id);
    }
	
	send_reply(pipes, 0x4f4b /*OK*/, buffer, len); //envoi réponse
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
	//initialiser la communication
	communication_pipes *pipes = init_pipes("tmp/$USER/erraid/pipes");

	//chargement toutes les taches de l'arborescence
	load_all_tasks(); //ça récupère tasks[] et nb_tasks
	printf("tâches chargées : %zu\n", tasks_count);

	list(pipes);

	printf("DÉMON LANCÉ\n");
	while(1){ //le démon ne s'arrête jamais sauf si on lui demande	
		time_t now = time(NULL);
		struct tm *current = localtime(&now);
		request_t request;
		int r = read_request(NULL, &request); //lecture requête depuis le tube de requêtes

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