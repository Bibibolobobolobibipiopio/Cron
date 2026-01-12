Le projet comporte 2 fichiers principaux erraid.c et tadmor.c.
 
# Erraid
 
## Création
Dès son exécution, erraid crée un répertoire pour les tubes de requêtes et de réponses. Les répertoires `/tasks`, `/pipes` et les tubes `/pipes/erraid-request-pipe`, `/pipes/erraid-reply-pipe` sont créés s'il n'existent pas.

## L'arborescence des tâches
Les tâches sont stockées dans le répertoire `/tmp/erraid/task`. A leur création, un sous répertoire qui aura comme nom l'id de la tâche, sera ajouté à `/tmp/erraid/task`. Il contient les fichiers `cmd`(commande de la tâche), `timing`(date à laquelle la tâche doit être exécutée), `times-exitcodes`(initialement vide puis l'historique d'exécution de la tâche), `stdout`(code de retour de la tâche) et `stderr`(code d'erreur de la tâche).
 
## Traitement des requêtes
La boucle principale `while(1)` d'erraid exécute les tâches et traite les requêtes envoyées par tadmor. Le démon ouvre le tube des requêtes via la méthode `default_pipes_dir`, puis va attendre une écriture sur le tube. Une fois que le tadmor envoie une requête, le démon appelle la fonction `read_request` pour l'exécuter. Il appellera ensuite une des fonctions du bloc switch du fichier `erraid.c` en fonction de l'opcode reçu.

## Exécution des tâches
L'exécution des tâches a lieu dans la boucle principale. Le démon compare le fichier timing de chaque tâche à la date actuelle, et détermine si elle doit être exécutée. Il va ensuite écrire la date actuelle dans `times-exitcodes` puis exécuter la commande du fichier `cmd`.
  
# Tadmor
  
## Envoi des requêtes
tadmor est le client qui permet à l’utilisateur d’interagir avec le démon erraid, il envoie des commandes.
D'abord, on analyse les options passées en argument (-c, -s, -p, -r, -l, -x, -o, -e, -P, -q) puis on construit une requête binaire correspondant à l’action demandée.
Après l’analyse des arguments, tadmor ouvre les deux tubes nommés situés dans le répertoire "/pipes" :
- le tube de requêtes : erraid-request-pipe (en écriture)
- le tube de réponses : erraid-reply-pipe (en lecture)
La requête envoyée commence toujours par un opcode sur 2 octets (big-endian).
Selon l’opcode, des données supplémentaires sont envoyées, comme l’identifiant d’une tâche (task_id) ou les paramètres nécessaires à la création ou à la combinaison de tâches.
Les écritures dans les tubes sont réalisées à l’aide de la fonction write_all 

 
## Réception des réponses
Après l’envoi d’une requête, tadmor attend une réponse sur le tube de réponses.
La réponse commence par un type de réponse (OK ou ER) sur 2 octets.
1)En cas d’erreur (ER), tadmor lit la taille du message d’erreur puis affiche le message correspondant sur la sortie d’erreur standard. 
2)En cas de succès (OK), le traitement dépend de la requête initiale :
- pour LIST : le client lit et affiche la liste des tâches avec leur identifiant, leur timing et leur commande 
- pour TIMES_EXITCODES : il lit l’historique des exécutions d’une tâche et affiche les dates et codes de retour 
- pour STDOUT et STDERR : il affiche le contenu des fichiers correspondants 
- pour CREATE, REMOVE, COMBINE et TERMINATE : il affiche le message ou l’identifiant renvoyé par le démon
La lecture des réponses est faite à l’aide de la fonction read_all

# Les fichiers auxiliaires
Nous avons plusieurs fichiers auxiliaires dans ce projet pour structurer le code pour l'implémentation des fonctionnalités:
- communication.c/communication.h : pour la communication entre le démon et le client via des tubes nommés (création, ouverture et fermeture des FIFO). Ces fichiers fournissent les fonctions pour garantir des lectures et écritures complètes, ainsi que les fonctions d’envoi de réponses (send_reply, send_reply_with_length).
- request.h : pour la structure request_t utilisée pour représenter une requête envoyée par tadmor et reçue par erraid (opcode et identifiant de tâche).
- types.h : ce fichier contient les structures principales du projet, notamment celles représentant une tâche, son timing et sa commande (simple ou séquentielle ou pipeline)
- util.c/util.h : ces fichiers regroupent des fonctions utilitaires utilisées dans plusieurs parties du projet, notamment pour la gestion des fichiers, l’affichage et la manipulation des données 
- exec.c/exec.h : dans ces fichiers on implémente l’exécution des tâches, notamment la vérification du moment d’exécution, création des processus et lancement des commandes associées aux tâches.
- load.c/load.h : pour assurer le chargement des tâches existantes au démarrage du démon à partir de l’arborescence des fichiers

