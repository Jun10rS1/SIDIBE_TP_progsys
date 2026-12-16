# SIDIBE_TP_progsys :compte rendu

**Binôme :** Sidibé Francis Junior
**Formation :** ENSEA, 2A — 2026/2027

1) Affichage d'un message d'acceille 

on commence par faire afficher un message d'acceuille , pour cela on va define un message , et on vca faire un appel a write avec une fonction dislay_message a laauelle on fait ensuite appel dans notre main.

2) Exécution de la commande saisie et retour au prompt (REPL : read–eval–print loop)


Mise en place de la boucle REPL (Read – Eval – Print – Loop) dans le main() pour lire une commande simple (sans argument), l'exécuter et réafficher le prompt.

Lecture (read_command) : Lecture sur l'entrée standard (STDIN_FILENO, descripteur 0) via read() en réservant 1 octet pour le caractère nul '\0'. Le retour à la ligne '\n' final est remplacé par '\0'.

Exécution (execute_command) :

Création d'un processus fils avec fork().

Dans le fils (pid == 0), remplacement de l'image mémoire par la commande demandée via execlp() (qui recherche automatiquement l'exécutable dans la variable d'environnement PATH). En cas d'échec, perror("execlp") est affiché et le fils quitte avec EXIT_FAILURE.

Dans le père (pid > 0), attente de la fin du fils avec wait() pour synchroniser l'affichage du prompt et éviter les processus Zombis.

3) Gestion de la sortie du shell avec la commande “exit” ou un ctrl +d

Le shell intercepte deux cas de sortie propre avant de lancer un processus fils, via la fonction is_exit_command() :

Commande interne exit : Comparaison avec strncmp. Cette commande doit être traitée directement par le processus père pour fermer le shell.

Combinaison Ctrl+D  : Sur un terminal, Ctrl+D envoie une fin de flux, ce qui fait retourner 0 à l'appel système read(). Cela permet de distinguer Ctrl+D (bytes_read == 0) d'une simple ligne vide où l'utilisateur appuie sur Entrée qui est ignorée.

Dans les deux cas, le shell affiche Bye bye et quitte avec succès.

4) Affichage du code de retour (ou du signal) de la commande précédente dans le prompt :

Le père récupère le statut de terminaison du fils via wait(&last_status) et l'analyse dans display_prompt() :

WIFEXITED(status) & WEXITSTATUS(status) : Si le fils s'est terminé normalement (exit() ou return), le prompt affiche exit:X .

WIFSIGNALED(status) & WTERMSIG(status) : Si le fils a été interrompu par un signal (testé avec cat tué via killall -9 cat, ou un ctrl+c), le prompt affiche sign:X (9 avec cat par exemple .

Le formatage du prompt est effectué en mémoire de façon bornée avec snprintf(), puis affiché via display_message() (write()). Un drapeau has_status permet de conserver le prompt avant la toute première commande.

5) Mesure du temps d’exécution de la commande en utilisant l’appel clock_gettime :

Pour mesurer la durée d'exécution réelle de chaque commande :

On utilise clock_gettime avec l'horloge CLOCK_MONOTONIC .

Le premier relevé est pris juste avant fork() et le second juste après le retour de wait().

La fonction compute_elapsed_ms() convertit la différence entre les deux struct timespec en millisecondes :


6) Exécution d’une commande complexe (avec arguments) : 

Pour supporter des commandes comportant des options et arguments (ex. ls -la, hostname -i, sleep 2) :

on fait un Découpage (parse_command) : Utilisation de strtok() avec les délimiteurs " \t" pour découper la chaîne saisie en tokens ( mots ) et remplir un tableau char *argv[MAX_ARGS] terminé par NULL. Les lignes ne contenant que des espaces (argc == 0) sont ignorées.

Ensuite on passe de execlp() à execvp(argv[0], argv), qui prend directement un tableau d'arguments de taille variable tout en conservant la recherche dans le PATH.


