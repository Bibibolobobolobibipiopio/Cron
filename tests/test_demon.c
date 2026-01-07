#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <endian.h>
#include <errno.h>

#include <../include/communication.h>
#include <../include/request.h>

int main(){
    //création des tubes de communication
    printf("DEBUG 1 : lancement du programme\n");
    communication_pipes *pipes = init_pipes("./test_pipes"); 
    printf("DEBUG 2 : retour de init_pipes\n");
    if(pipes == NULL){
        perror("Erreur : init_pipes\n"); 
        exit(1); 
    }

    printf("DÉMON LANCÉ\n"); 
    printf("En attente de requêtes...\n");

    request_t request;
    while(1){
        int r = read_request(pipes, &request); 

        if(r == 1){
            printf("[DÉMON] Requête reçue : opcode=0x%04x, task_id=%lu\n", request.opcode, request.task_id); 
            
            //pour tester, on peut répondre immédiatement avec un code OK

            send_reply(pipes, 0x4f4b /*OK*/,NULL, 0);

            printf("[DÉMON] Réponse envoyée au client\n");
            break; //pour ce test, on sort après une requête
        }else if(r<0){
            fprintf(stderr, "Erreur lors de la lecture de la requête\n"); 
        }
        usleep(100000); //0.1s
    }   
    free_pipes(pipes);
    return 0;
}