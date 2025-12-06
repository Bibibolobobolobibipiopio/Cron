#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>

#include <communication.h>
#include <request.h>
#include <util.h>

int stop = 0;

void terminate_handler(int sig){
	(void)sig;
	stop = 1;
}

//creation tube avec droits lecture et écriture
int create_pipe(const char *path){
    unlink(path); //supp si le fichier existe deja
    
    if(mkfifo(path, 0660)<0){
        perror("mkfifo");
        return -1;
    }
    
    return 0;
}

//ouverture tubes avces flags
int open_pipe(const char *path, int flags){
    struct stat st;

    //tube existe pas
    if(stat(path, &st) ==-1){
        return -1;
    }
    
    return open(path, flags);
}

//creation repo + tubes + ouverture tubes
communication_pipes *init_pipes(char *pipes_dir){
    communication_pipes *pipes = malloc(sizeof(communication_pipes));
    if (pipes==NULL){
        return NULL;
    }
    
    //pas encoire ouvert
    pipes->request_fd =-1;
    pipes->reply_fd =-1;
    pipes->pipes_dir =strdup(pipes_dir);
    
    //création repo si n'existe pas
    if(mkdir(pipes_dir,0755) ==-1){
        free(pipes->pipes_dir);
        free(pipes);
        return NULL;
    }
    
    //creation chemins
    char request_path[265];
    char reply_path[256];
    snprintf(request_path, sizeof(request_path), "%s/%s", pipes_dir, REQUEST);
    snprintf(reply_path, sizeof(reply_path), "%s/%s", pipes_dir, REPLY);
    
    //creation tubes
    if(create_pipe(request_path) ==-1 ||create_pipe(reply_path) ==-1){
        free(pipes->pipes_dir);
        free(pipes);
        return NULL;
    }
    
    //ouverture tube de requêtes en RDONLY et NONBLOCK
    pipes->request_fd = open_pipe(request_path, O_RDONLY | O_NONBLOCK);
    if(pipes->request_fd == -1){
        unlink(request_path);
        unlink(reply_path);
        free(pipes->pipes_dir);
        free(pipes);
        return NULL;
    }
    
    //ouverture tube de réponses en WRONLY
    pipes->reply_fd = open_pipe(reply_path, O_WRONLY);
    if (pipes->reply_fd == -1){
        close(pipes->request_fd);
        unlink(request_path);
        unlink(reply_path);
        free(pipes->pipes_dir);
        free(pipes);
        return NULL;
    }
    
    return pipes;
}

void free_pipes(communication_pipes *pipes) {
    if(pipes == NULL){
    	return;
    }

//on ferme les descripteurs s'ils sont ouverts
    if(pipes->request_fd !=-1){
    	close(pipes->request_fd);
    }

    if(pipes->reply_fd != -1){
    	close(pipes->reply_fd);
    }
    
    //chemins pour supprimer
    char request_path[256];
    char reply_path[256];
    snprintf(request_path, sizeof(request_path), "%s/%s", pipes->pipes_dir, REQUEST);
    snprintf(reply_path, sizeof(reply_path), "%s/%s", pipes->pipes_dir, REPLY);
    
    //supprimer fichiers des tubes
    unlink(request_path);
    unlink(reply_path);
    
    free(pipes->pipes_dir);
    free(pipes);
}

//arrêt du démon quand avec ctrl
void signal_handlers(void){
    struct sigaction action;

    memset(&action, 0, sizeof(action));
    action.sa_handler = terminate_handler;
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
}