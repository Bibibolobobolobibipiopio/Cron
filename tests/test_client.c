#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <endian.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>

int main(){
    //On ouvre le tube crée par le démon
    int req = open("./test_pipes/erraid-request-pipe", O_RDWR);
    int rep = open("./test_pipes/erraid-reply-pipe", O_RDWR);

    if(req < 0 || rep < 0){
        perror("Erreur ouverture des tubes\n");
        exit(1);
    }

    //On envoie une requête de type LIST (opcode 0x4c53)
    uint16_t opcode = htobe16(0x4c53); //conversion en big-endian
    ssize_t w = write(req, &opcode, sizeof(opcode));
    
    if(w < 0){
        perror("Erreur écriture requête\n");
        close(req);
        close(rep);
        exit(1);
    }                                           

    printf("[CLIENT] Requête LS envoyée au démon\n"); 

    //On attend la réponse du démon
    uint16_t anstype_be;
    ssize_t r = read(rep, &anstype_be, sizeof(anstype_be));
    
    if(r < 0){
        perror("Erreur lecture réponse\n");
        close(req);
        close(rep);
        exit(1);
    }

    uint16_t anstype = be16toh(anstype_be); //conversion en little-endian
    printf("[CLIENT] Réponse reçue du démon : anstype=0x%04x\n", anstype);

    return 0;

}
