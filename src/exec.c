#include <stdio.h>   
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <time.h>
#include <endian.h>
#include <string.h>
#include <errno.h>

//#include "exec.h"
//#include "task.h"

//Fonction pour écrire les logs après chaque exécution de tâche
static void run_log (uint64_t task_id, uint16_t exitcode){ 
    char path[100]; 
    sprintf(path, "tasks/%lu/times-exitcodes", task_id);

    int fd = open(path, O_WRONLY | O_APPEND | O_CREAT, 0666);
    if(fd < 0){
        perror("Erreur lors de l'ouverture du fichier"); 
        return;
    }

    //Le temps actuel
    time_t current_time = time(NULL); 

    //Convertion en big-endian
    int64_t time_be = htobe64((int64_t)current_time);
    uint16_t exitcode_be = htobe16(exitcode);

    //Écriture dans le fichier
    write(fd, &time_be, sizeof(time_be));
    write(fd, &exitcode_be, sizeof(exitcode_be));

    close(fd); 
}

int main(){
    run_log(12,2); 
    printf("Écriture du log terminée.\n");
    return 0;
}