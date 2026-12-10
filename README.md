# TP Cassage de mots de passe MD5 en parallèle avec MPI

## But du TP

Les mots de passe ne sont (presque) jamais stockés en clair : on enregistre leur
**empreinte** (hash) calculée par une fonction de hachage. Pour authentifier un
utilisateur, on recalcule l'empreinte du mot de passe saisi et on la compare à
celle qui est stockée. La fonction est à sens unique : à partir de l'empreinte,
on ne sait pas « remonter » au mot de passe.

En pratique, on dispose d'attaques plus malignes (dictionnaires de mots de passe
courants, rainbow tables, exploitation des faiblesses de la
fonction de hachage) mais l'attaque générique qui finit toujours par aboutir est
la **force brute** : essayer tous les mots de passe possibles, calculer leur
empreinte, et s'arrêter dès qu'on retrouve l'empreinte cible. C'est coûteux, mais
**massivement parallélisable** : chaque mot de passe candidat peut être testé
indépendamment des autres, et c'est précisément ce qui nous intéresse ici.

L'objectif de ce TP est de :

1. partir d'un casseur **séquentiel** fourni (`bruteforce.c`) ;
2. écrire une version **parallèle en MPI** qui répartit le travail sur plusieurs
   processus et retrouve le mot de passe plus vite.

La fonction de hachage utilisée est **MD5**. Elle est aujourd'hui considérée comme
cryptographiquement cassée (ce qui tombe bien pour un TP) mais le schéma de
parallélisation que vous allez écrire reste valable pour n'importe quelle fonction
de hachage.

> ⚠️ Ce code est à but strictement pédagogique. N'attaquez que des empreintes que
> vous avez le droit de tester (les vôtres, celles fournies dans le TP).

## Fichiers fournis

| Fichier          | Rôle |
|------------------|------|
| `md5.c`, `md5.h` | Implémentation de MD5. Une seule fonction publique : `md5sum`. |
| `bruteforce.c`   | Le casseur **séquentiel** à paralléliser. |
| `testmd5.c`      | Petit utilitaire pour calculer le MD5 d'une chaîne (utile pour fabriquer vos propres cibles). |
| `makefile`       | Compilation du séquentiel. |

### L'interface MD5

```c
void md5sum(void *data, size_t length, uint8_t *digest);
```

`md5sum` calcule l'empreinte des `length` octets pointés par `data` et écrit les
**16 octets** du résultat dans `digest` (qui doit donc faire au moins 16 octets).
C'est tout ce dont vous avez besoin : vous n'avez pas à comprendre l'intérieur de
`md5.c` pour faire le TP.

Pour fabriquer une empreinte cible à partir d'un mot connu :

```sh
gcc -O3 -Wall testmd5.c md5.c -o testmd5
./testmd5 yoda        # affiche 8280de3ef89855b206c1d74510deb424
```

L'empreinte est affichée sous forme d'une chaîne hexadécimale de 32 caractères,
directement utilisable comme argument de `bruteforce` (voir plus bas).

## Ce que fait le code séquentiel (`bruteforce.c`)

Le casseur cherche un mot de passe qui produit une **empreinte cible** donnée,
sous deux hypothèses fixées par des constantes :

```c
#define CHARSET_LENGTH 36
char charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";  // alphabet autorisé
#define MAX_LENGTH 6                                       // longueur maximale
```

Les candidats sont donc tous les mots de **1 à 6 caractères** formés de minuscules
et de chiffres. L'**empreinte cible** est passée en argument sur la ligne de
commande, sous forme d'une chaîne hexadécimale de 32 caractères.

### La fonction `crack`

L'énumération de tous les candidats se fait par **récursivité**. L'idée : on
construit le mot caractère par caractère.

```c
int crack(char *password, int current_length, int max_length,
          uint8_t *target, uint8_t *digest);
```

À chaque appel, `password` contient déjà un préfixe de `current_length`
caractères. La fonction :

1. calcule le MD5 du préfixe courant et le compare à la cible ;
   si ça correspond, elle termine le mot par `'\0'` et renvoie `1` (trouvé) ;
2. sinon, si on a atteint `max_length`, elle renvoie `0` ;
3. sinon, pour chaque caractère de l'alphabet, elle l'ajoute en position
   `current_length` et **se rappelle récursivement** sur le mot allongé.

Autrement dit, elle explore en profondeur l'**arbre** de tous les mots :
`a`, `aa`, `aaa`, … puis en remontant `aab`, etc. On teste donc aussi les mots
plus courts que `MAX_LENGTH`.

`main` se contente d'appeler `crack` sur un mot vide (`current_length = 0`) et
d'afficher le résultat.

### Compilation et exécution du séquentiel

```sh
make
./bruteforce 8280de3ef89855b206c1d74510deb424        # le hash à casser en argument
```

Mesurez le temps d'exécution (`time ./bruteforce <hash>`) : c'est votre
**référence** pour évaluer l'accélération de la version parallèle.

## Travail à réaliser : la version MPI

Vous devez écrire `bruteforce_mpi.c`, une version parallèle qui retrouve le même
mot de passe en répartissant le travail sur `N` processus MPI.

### Découper le travail en tâches : les préfixes

L'idée centrale est de **découper l'espace de recherche en tâches indépendantes**.
Une tâche naturelle : fixer les **premiers caractères** du mot de passe, et laisser
un processus explorer tous les mots qui commencent par ces caractères.

Choisissez une **longueur de préfixe** `PREFIX_LENGTH` (par exemple 2). Il y a alors
`CHARSET_LENGTH ^ PREFIX_LENGTH` préfixes possibles (soit 36² = 1296 pour un préfixe
de 2). **Chaque préfixe est une tâche** : « explore tous les mots de passe qui
commencent par `ab` ». Ces tâches sont indépendantes. C'est ce qui rend la
parallélisation possible.

Remarquez que votre fonction `crack` sait déjà faire ça : si `password` contient
déjà le préfixe et que vous l'appelez avec `current_length = PREFIX_LENGTH`, elle
explore exactement le sous-arbre correspondant.

Il vous faut donc une routine qui **énumère les préfixes** un par un (un compteur
en base `CHARSET_LENGTH`, comme un odomètre), afin de les distribuer.

### Le schéma maître-travailleur

Répartissez les tâches selon un schéma **maître-travailleur** (master/worker), bien
adapté quand les tâches ont des durées imprévisibles (le mot peut être trouvé
très tôt ou jamais) :

- **Le maître** (processus de rang 0) ne calcule aucun hash. Il tient la liste des
  préfixes à traiter et **distribue le travail à la demande** :
  - il envoie un préfixe de départ à chaque travailleur ;
  - puis, à chaque fois qu'un travailleur a fini sa tâche et renvoie son résultat, il
    lui envoie **le préfixe suivant** — tant qu'il en reste.
- **Les travailleurs** (rangs 1 à N-1) tournent en boucle : recevoir un préfixe,
  explorer tous les mots qui en découlent (`crack`), renvoyer le résultat au
  maître, et attendre la tâche suivante.

Cette distribution **dynamique** (plutôt qu'un découpage fixe décidé à l'avance)
équilibre naturellement la charge : un travailleur qui tombe sur des préfixes rapides
en traitera davantage.

Quelques points de conception à régler :

- **Comment un travailleur sait-il quoi faire d'un message reçu ?** Utilisez les
  **étiquettes** (`tag`) de MPI pour distinguer les types de messages : « voici une
  tâche », « j'ai trouvé », « je n'ai pas trouvé », « tu peux t'arrêter ».
- **Que renvoie un travailleur au maître ?** Au minimum l'information « trouvé / pas
  trouvé », et en cas de succès, le mot de passe lui-même.
- **Fonctions MPI utiles** : `MPI_Send`, `MPI_Recv`. Côté maître, pour recevoir
  d'un travailleur quelconque sans savoir lequel répondra en premier, pensez à
  `MPI_ANY_SOURCE` et `MPI_ANY_TAG` (la structure `MPI_Status` vous dit ensuite
  **qui** a répondu et **avec quelle étiquette**).

### La terminaison propre (le point délicat)

Le piège de ce TP est la **terminaison**. Il faut que **tous** les processus
arrivent à `MPI_Finalize` et que le programme se termine proprement, dans les deux
cas :

1. **Le mot de passe est trouvé.** Un travailleur le signale au maître. Il faut alors
   **arrêter de distribuer de nouvelles tâches** : le maître ne doit plus envoyer
   de préfixes, mais ordonner à chaque travailleur de s'arrêter (par exemple avec une
   étiquette « fin »). Attention : au moment où le mot est trouvé, d'autres travailleurs
   sont peut-être **encore en train de calculer**. Le maître doit continuer à
   **recevoir leurs réponses** avant de les libérer, sinon ils resteront bloqués
   dans un `MPI_Send` sans destinataire à l'écoute.

2. **Tous les préfixes ont été testés sans succès.** Même logique : quand il n'y a
   plus de tâche à distribuer, le maître signale la fin à chaque travailleur au fur et
   à mesure qu'ils redeviennent disponibles.

Dans les deux cas, l'invariant à maintenir côté maître est :
**un travailleur à qui on a envoyé une tâche doit recevoir ensuite, tôt ou tard, soit
une nouvelle tâche, soit un ordre d'arrêt.** Tenez à jour un **compteur de travailleurs
occupés** et ne quittez la boucle du maître que lorsqu'il n'y a plus de tâche *et*
plus de travailleur en cours. Côté travailleur, la boucle se termine quand il reçoit l'ordre
d'arrêt.

Un `MPI_Recv` qui ne reçoit jamais son message, ou un `MPI_Send` dont personne ne
lit le résultat : voilà les deux façons classiques de se retrouver avec un
programme qui **ne se termine jamais** (interblocage). Testez !

## Analyse et expérimentations

- **Mesure de l'accélération.** Faites varier le nombre de processus
  (`-np 2, 4, 8, …`) et tracez le temps d'exécution. Calculez l'accélération
  (*speedup*) par rapport au séquentiel. Est-elle linéaire ? Pourquoi ?
- **Granularité.** Que se passe-t-il si `PREFIX_LENGTH` est trop petit (peu de
  tâches, mauvais équilibrage) ou trop grand (beaucoup de tâches minuscules, coût
  de communication) ? Trouvez un bon compromis.
- **Affichage de la progression.** Le maître peut afficher le pourcentage de tâches
  terminées, pratique pour les recherches longues.

## Pour aller plus loin

- **Arrêt anticipé plus agressif.** Dans la version de base, les travailleurs finissent
  leur tâche courante avant d'être arrêtés. Comment interrompre plus tôt un calcul
  devenu inutile ? (piste : communications non bloquantes, `MPI_Iprobe`.)
- **Augmentez la difficulté** : mots de passe plus longs, ou jeu de caractères (charset) plus large.

## Rendu

Chaque étudiant reçoit une **empreinte MD5 personnelle** à casser.

1. **Complétez le fichier `resultats.md`** avec :
   - votre **hash** (celui qui vous a été attribué) ;
   - le **mot de passe** que vous avez retrouvé ;
   - vos **mesures de temps d'exécution** : le temps de la version séquentielle, et
     ceux de la version MPI pour plusieurs nombres de processus (`-np 2, 4, 8, …`) ;
   - un **court paragraphe de conclusion** : accélération obtenue, est-elle linéaire,
     ce qui la limite, et ce que vous avez appris.

2. **Nettoyez le projet** : supprimez tous les fichiers produits par le compilateur
   (fichiers objets `*.o` et exécutables).
   La cible `make clean` le fait pour les fichiers du séquentiel.

3. **Créez une archive** de votre dossier de projet et déposés-le sur Eurêka.
