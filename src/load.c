#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <stdbool.h>
#include <endian.h>
#include "../include/util.h"
#include <dirent.h>
#include <errno.h>

/// @brief Type de commande : Commande Simple. (0x5349)
#define TYPE_SI 0x5349
/// @brief Type de commande : Séquence de commandes. (0x5351)
#define TYPE_SQ 0x5351

/// @brief Nombre maximum de tâches que le système peut gérer. (1024)
#define MAX_TASKS 1024

/**
 * @brief Définit la périodicité d'exécution d'une tâche.
 */
typedef struct {
    uint64_t minutes; ///< Masque binaire des minutes (0-59) pour l'exécution.
    uint32_t hours;   ///< Masque binaire des heures (0-23) pour l'exécution.
    uint8_t daysofweek; ///< Masque binaire des jours de la semaine (bit 0=Dimanche).
} timing;

/**
 * @brief Représente une commande simple (#TYPE_SI) ou une séquence de commandes (#TYPE_SQ).
 */
typedef struct command {
    uint16_t type;               ///< Type de commande : TYPE_SI ou TYPE_SQ.
    char **argv;              ///< Liste des arguments pour TYPE_SI, ou NULL pour TYPE_SQ.
    uint32_t argc;            ///< Nombre d'arguments (TYPE_SI) ou de sous-commandes (TYPE_SQ).
    struct command *sous_commandes; ///< Tableau des sous-commandes pour TYPE_SQ, ou NULL pour TYPE_SI.
} command;

/**
 * @brief Structure complète représentant une tâche planifiée.
 */
typedef struct {
    uint64_t id;              ///< Identifiant unique de la tâche.
    timing timing;            ///< Périodicité d'exécution de la tâche.
    command cmd;              ///< Commande à exécuter.
    char *times_exitcodes_path; ///< Chemin vers le fichier d'enregistrement des exécutions passées.
} task;

/** @brief Tableau statique stockant toutes les tâches chargées. Limité par #MAX_TASKS. */
static task tasks[MAX_TASKS];
/** @brief Compteur du nombre de tâches actuellement chargées dans le tableau #tasks. */
static size_t tasks_count=0;


/**
 * @brief 
 *  Cette fonction ouvre le fichier spécifié, lit exactement 2 octets, 
 * @param path Le chemin du fichier à lire.
 * @param out Pointeur vers le uint16_t où stocker la valeur lue et convertie.
 * @return int  Retourne 0 en cas de succès, ou -1 en cas d'échec (échec de l'ouverture du fichier ou de la lecture). 
 */
static int read_uint16_be(const char *path, uint16_t *out){
    int fd = open(path, O_RDONLY);
    if(fd<0) return -1;

    uint16_t tmp;
    if(read(fd, &tmp,2)!=2){
        close(fd);
        return -1;
    }
    close(fd);

    *out= be16toh(tmp);
    return 0;
}

int load_timing(const char *path, timing *t) {
    int fd = open(path, O_RDONLY);
    if(fd < 0) return -1;
    uint64_t min;
    uint32_t hrs;
    uint8_t days;
    if(read(fd, &min, 8) != 8) { close(fd); return -1; }
    if(read(fd, &hrs, 4) != 4) { close(fd); return -1; }
    if(read(fd, &days, 1) != 1) { close(fd); return -1; }
    close(fd);
    t->minutes = be64toh(min);
    t->hours = be32toh(hrs);
    t->daysofweek = days;
    return 0;
}

/**
 * @brief Lit une chaîne de caractères à partir d'un descripteur de fichier.
 * * Lit d'abord une longueur de 4 octets (big-endian), puis alloue de la mémoire 
 * pour la chaîne et lit les octets correspondants. Ajoute un caractère nul ('\0') à la fin.
 *
 * @param fd Le descripteur de fichier ouvert d'où lire.
 * @param out_len Pointeur vers uint32_t pour stocker la longueur de la chaîne lue (peut être NULL).
 * @return char* Pointeur vers la chaîne de caractères allouée. Retourne NULL en cas d'erreur de lecture, 
 * d'allocation, ou si la longueur lue est zéro.
 */
char *load_string(int fd, uint32_t *out_len) {
    uint32_t len_be;
    if(read(fd, &len_be, 4) != 4) return NULL;
    uint32_t len = be32toh(len_be);
    if(len == 0) return NULL;
    char *buf = malloc(len + 1);
    if(!buf) return NULL;
    if(read(fd, buf, len) != (ssize_t)len) {
        free(buf);
        return NULL;
    }
    buf[len] = '\0';
    if(out_len) *out_len = len;
    return buf;
}

/**
 * @brief Lit la liste d'arguments (argv) pour une commande simple (TYPE_SI) depuis un descripteur de fichier.
 * * Lit le nombre d'arguments (argc) suivi de chaque argument sous forme de chaîne (via load_string).
 * * @param fd Le descripteur de fichier ouvert d'où lire les arguments.
 * @param cmd Pointeur vers la structure command où stocker argv et argc.
 * @return int Retourne 0 en cas de succès, -1 en cas d'échec (lecture, allocation ou argc < 1).
 */
int load_args(int fd, command *cmd) {
    uint32_t argc_be;
    if(read(fd, &argc_be, 4) != 4) return -1;
    cmd->argc = be32toh(argc_be);
    if(cmd->argc < 1) return -1;
    cmd->argv = malloc(sizeof(char*) * cmd->argc);
    if(!cmd->argv) return -1;
    for(uint32_t i = 0; i < cmd->argc; i++) {
        uint32_t len;
        char *s = load_string(fd, &len);
        if(!s) return -1;
        cmd->argv[i] = s;
    }
    return 0;
}

/**
 * @brief Ouvre un fichier et charge la liste d'arguments pour une commande.
 * * C'est un wrapper autour de load_args qui gère l'ouverture et la fermeture du fichier.
 * * @param path Le chemin du fichier à lire.
 * @param cmd Pointeur vers la structure command à remplir.
 * @return int Retourne 0 en cas de succès, -1 en cas d'échec.
 */
int load_argv(const char *path, command *cmd){
    int fd=open(path, O_RDONLY);
    if (fd<0)return -1;

    int ret=load_args(fd, cmd);
    close(fd);
    return ret;
}

/**
 * @brief Charge une commande, simple (SI) ou séquence (SQ), depuis un répertoire.
 *
 * Lit le type de commande depuis le fichier 'type'. Si c'est un TYPE_SI, charge 'argv'. 
 * Si c'est un TYPE_SQ, lit les sous-commandes récursivement depuis les sous-répertoires numériques.
 * * @param dirpath Le chemin du répertoire de la commande (ex: 'tasks/123/cmd').
 * @param cmd Pointeur vers la structure #command à remplir.
 * @return int Retourne 0 en cas de succès, -1 en cas d'erreur de lecture ou de format.
 */
int load_command(const char *dirpath, command *cmd) {
    char path[512];

    snprintf(path,sizeof(path),"%s/type",dirpath);
    uint16_t type;

    if (read_uint16_be(path, &type)<0) return -1;

    cmd->type = type;
    cmd->argv = NULL;
    cmd->sous_commandes = NULL;
    cmd->argc = 0;

    if (cmd->type == TYPE_SI) {
        // Commande simple
        snprintf(path,sizeof(path),"%s/argv",dirpath);
        return load_argv(path, cmd);
    }

    else if (cmd->type == TYPE_SQ) {
        DIR *d=opendir(dirpath);
        if(!d) return -1;
        struct dirent *ent;
        size_t count=0;

        while ((ent = readdir(d)) != NULL) {
        if (is_number(ent->d_name)) {
            count++;
        }
        }

        cmd->argc = count;
        cmd->sous_commandes = calloc(count, sizeof(command));
        rewinddir(d);

        size_t idx=0;

        while ((ent = readdir(d)) != NULL) {
        if (is_number(ent->d_name)) {
            snprintf(path, sizeof(path), "%s/%s", dirpath, ent->d_name);
            if (load_command(path, &cmd->sous_commandes[idx]) < 0) {
                closedir(d);
                return -1;
            }
            idx++;
        }
        }
        closedir(d);

        return 0;
    }
    return -1;
}

/**
 * @brief Ajoute une tâche à la liste statique des tâches chargées.
 * * Copie la tâche fournie dans le tableau global #tasks si l'espace le permet. Alloue 
 * dynamiquement de la mémoire pour le chemin des codes de sortie si spécifié.
 * * @param t Pointeur vers la tâche constante à copier et ajouter.
 */
void add_task(const task *t){
    if (tasks_count >=MAX_TASKS){
        fprintf(stderr,"Erreur:tableau de tâches plein \n");
        return;
    }
    tasks[tasks_count]=*t;
    if(t->times_exitcodes_path){
        tasks[tasks_count].times_exitcodes_path=strdup((t->times_exitcodes_path));
    }
    tasks_count++;
}

/**
 * @brief Charge une tâche complète (timing, commande et chemin des logs) en utilisant son ID.
 * * La tâche est chargée à partir d'une structure de répertoires standard ("tasks/<id>/...").
 * * @param id L'identifiant unique de la tâche à charger.
 * @param task Pointeur vers la structure task à remplir.
 * @return int Retourne 0 en cas de succès, -1 en cas d'erreur lors du chargement des composants.
 */
int load_task(uint64_t id, task *task) {
    char path[256];
    task->id = id;

    snprintf(path, sizeof(path), "tasks/%lu/timing", id);
    if(load_timing(path, &task->timing) < 0) return -1;

    snprintf(path, sizeof(path), "tasks/%lu/cmd", id);
    if(load_command(path, &task->cmd) < 0) { return -1; }

    snprintf(path, sizeof(path), "tasks/%lu/times-exitcodes", id);
    task->times_exitcodes_path = strdup(path);

    return task->times_exitcodes_path ? 0 : -1;
}

/**
 * @brief Charge toutes les tâches planifiées depuis le répertoire "tasks/".
 * * Parcourt les sous-répertoires numériques dans "tasks/" (chaque nom de répertoire est l'ID de la tâche), 
 * charge chaque tâche valide et l'ajoute au tableau statique #tasks.
 * * @return int Retourne 0 en cas de succès, -1 si le répertoire "tasks" ne peut pas être ouvert.
 */
int load_all_tasks(void){
    DIR *d = opendir("tasks");
    if (!d) return -1;

    struct dirent *ent;

    while ((ent = readdir(d)) != NULL) {
        if (!is_number(ent->d_name)){continue;}

        uint64_t id = strtoull(ent->d_name, NULL, 10);

        task t;
        if (load_task(id, &t) == 0) add_task(&t);
    }


    closedir(d);
    return 0;
}

/**
 * @brief Affiche une séquence d'octets en n'affichant que les caractères ASCII imprimables.
 * * Remplace les caractères non imprimables par un point ('.') pour une visualisation de débogage.
 * * @param buf Pointeur vers le buffer d'octets à afficher.
 * @param len La longueur du buffer.
 */
void print_bytes(const char *buf, uint32_t len) {
    for(uint32_t i = 0; i < len; i++) {
        unsigned char c = buf[i];
        if(c >= 32 && c <= 126)
            printf("%c", c);
        else
            printf(".");
    }
}

/**
 * @brief Affiche récursivement les détails d'une structure command.
 * * Gère l'affichage des commandes simples (SI) et des séquences (SQ) avec indentation.
 * * @param cmd Pointeur vers la structure command à afficher.
 * @param depth Le niveau d'indentation (profondeur) actuel pour l'affichage des sous-commandes.
 */
void print_command(const command *cmd, int depth) {
    for(int i = 0; i < depth; i++) printf("  ");
    if(cmd->type == TYPE_SI) {
        printf("SI ");
        for(uint32_t i = 0; i < cmd->argc; i++) {
            printf("[");
            print_bytes(cmd->argv[i], strlen(cmd->argv[i]));
            printf("] ");
        }
        printf("\n");
    } else if(cmd->type == TYPE_SQ) {
        printf("SQ (%u subcommands)\n", cmd->argc);
        for(uint32_t i = 0; i < cmd->argc; i++)
            print_command(&cmd->sous_commandes[i], depth + 1);
    } else {
        printf("Erreur\n");
    }
}

/**
 * @brief Affiche les détails complets d'une tâche.
 * * Inclut l'ID, le timing et la commande associée (qui est imprimée récursivement).
 * * @param t Pointeur vers la structure task à afficher.
 */
void print_task(const task *t) {
    printf("TASK %lu\n", t->id);
    printf("  Timing:\n");
    printf("    minutes: %lu\n", t->timing.minutes);
    printf("    hours:   %u\n", t->timing.hours);
    printf("    days:    %u\n", t->timing.daysofweek);
    printf("  Command:\n");
    print_command(&t->cmd, 1);
    printf("  times-exitcodes path: %s\n", t->times_exitcodes_path);
}

/**
 * @brief Point d'entrée principal du programme.
 * * Tente de charger toutes les tâches depuis le système de fichiers, puis les affiche.
 * * @return int Retourne 0 en cas de succès, ou 1 en cas d'échec du chargement des tâches.
 */
int main(void) {
    if (load_all_tasks() < 0) {
        printf("Erreur: impossible de charger les tâches.\n");
        return 1;
    }

    printf("=== TÂCHES CHARGÉES : %zu ===\n", tasks_count);

    for (size_t i = 0; i < tasks_count; i++) {
        printf("\n===========\n");
        print_task(&tasks[i]);
    }

    return 0;
}
