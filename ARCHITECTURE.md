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

 
## Réception des réponses


# Les fichiers auxiliaires
 

