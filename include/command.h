#ifndef COMMAND_H
#define COMMAND_H
#include <stdint.h>

#define SIMPLE_CMD 0x5349 // 'SI'
#define SEQUENCE_CMD 0x5351  // 'SE'

//structure représentant une commande simple ou une séquence de commandes
struct command {
     uint16_t type ; //type de commande : simple ou séquence
    
     //Pour commande simple : 
    int argc ; 
    char ** argv ; //tableau des arguments
    
    //Pour séquence de commandes : 
    int nb_commands ;
    struct command * commands ; //tableau de sous-commandes
};

#endif