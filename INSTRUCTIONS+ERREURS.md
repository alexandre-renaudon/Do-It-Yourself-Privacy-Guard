# Instructions pour l'utilisation de Github et erreurs à suivre

## Github

### Avant de commit

Avant tout commit et push, il faut supprimer les dossier obj et dir qui seront créés lors du make. Pour ce faire,
il suffira juste d'utiliser la commande **make clean**.

### Changer de branche

Avant de pouvoir changer de branche, il faudra probablement d'abord faire un **git fetch origin** lorsque vous êtes sur
la branche principale.

Ensuite, pour pouvoir changer de branche de travail, il faudra utiliser la commande **git checkout nomDeBranche** (dans ce git par exemple, si vous voulez rejoindre la branche **Phase1**, il faudra donc faire **git checkout Phase1**).

Une fois ceci fait, le fonctionnement sera comme d'habitude -> git add -> git commit -> git push

### Que faire en cas de conflit lors du git push

S'il y a un conflit, c'est que vous êtes en retard par rapport au repo Git. Il peut être dû au fait que quelqu'un d'autre a push ses changement avant vous ou autre.
Si les changements qui ont eu lieu ne concerne aucun de vos fichiers, un git pull DEVRAIT normalement tout régler. Mais si vous avez effectué des changments au même endroits,
créés des fonctions du même nom,... Il faudra là aussi faire un git pull, mais aussi dire quels changements il faut garder entre les votre et celui du git pull.

Si vraiment vous doutez sur comment régler ça, hésitez pas à me demander


## Erreurs

J'ai mis cette partie là juste pour dire de faire attention sur le formatage des types, j'ai une erreur lors de la compilation de ses rsa_tools et bezout car
il utilise **llu** et il compare des uint64 et int64. Il faudra donc voir si c'est normal ou pas.

De plus, son rsa_common_head déclare un extern file, qu'il faudra déclarer obligatoirement dans le phase1.c je pense, sinon le code ne compile pas.
