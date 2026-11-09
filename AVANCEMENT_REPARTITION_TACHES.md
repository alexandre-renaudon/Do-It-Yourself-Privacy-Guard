# Avancement du projet : Répartition

## Avancement du projet (PHASE 2-3 : DATE MAX = 10/11)

N'oubliez pas d'installer GMP sur vos pc (Si c'est pas possible, dites le moi et je le mettrais en local dans le projet).

Pour les tâches suivantes, voir directement le PDF pour avoir le format complet

### Phase 2 

- [x] Mettre à jour le Makefile pour la phase 2 <mark>| **Raf - Terminé -** |</mark>

- [x] Ecrire la fonction void puissance mod n gmp(mpz t res,uint64 a, uint64 e, uint64 n) <mark>| **Raf - Terminé -** | </mark>
- [x] Test de la fonction <mark>| **Alex - Terminé** | </mark>

- [x] Ecrire les fonctions utiles pour :
	- [x] chiffrer un bloc et déchiffrer un bloc chiffré, <mark>| **Raf - Terminé -** |</mark>
	- [x] chiffrer un message par blocs depuis un fichier et écrire le chiffré dans un fichier, <mark>| **Raf - Terminé -** | </mark>
	- [x] déchiffrer un message chiffré par blocs, depuis un fichier et écrire le résultat dans un fichier. <mark>| **Pierre - Terminé -** | </mark>
	- [x] définir une méthode pour envoyer par mail les clefs publiques à des correspondants : base 64, conversion en hexad´ecimal utf8, ou autre, faîtes un choix. Ce choix peut impliquer des fonctions supplémentaires de conversion. Echanger vos clefs publiques dans l’´equipe. <mark>|**Alex - Terminé** | </mark>
- [x] Tests des fonctions <mark>|**Alex - Terminé** | </mark>

- [x] Une fonction qui convertit le chiffré en base64 et met le résultat dans un nouveau fichier. <mark>|**Pierre - Terminé -** | </mark>
- [x] Une fonction qui convertit un fichier en base64 en binaire et met le résultat dans un nouveau fichier. <mark>| **Raf - Terminé -** | </mark>
- [x] Test des 2 fonctions <mark>| **Alex - Terminé** | </mark>

### Phase 3

- [x] Mettre à jour le Makefile pour la phase 3 <mark>| **Raf - Terminé -** |</mark>

- [x] Créer un fichier phase3.c pour les fonctions de l'interprète, qui sera appelé dans main.c qui correspondra à notre programme principal <mark>| **Raf - Terminé -** |</mark>

Pour les tâches suivantes, il faut suivre ce qui est dit dans la Phase 3 ET le pdf interprète, qui liste les différentes fonctions à 
écrire et utiliser (ex : listkeys [<keyid>] : liste l’ensemble des clefs présentes en donnant leur identificateur et leur type => implémenter la fonction dans phase3.c, et l'appeler dans la fonction de l'interprète en fonction de ce que l'user entre comme commande). 

- [ ] Création de l'interprète de commandes: 
	- [x] Gestion des clefs de chiffrement de l’utilisateur (V1.1) : 
		- [x] quit <mark>| **Raf - Terminé -** | </mark>
  		- [x] listkeys <mark>| **Raf - Terminé -** | </mark>
    	- [x] rmkeys <mark>| **Raf - Terminé -** | </mark>
       	- [x] newkeys <mark>| **Raf - Terminé -** | </mark>
      	- [x] crypt <mark>| **Pierre - Terminé -** | </mark>
  		- [x] uncrypt <mark>| **Pierre - Terminé -**| </mark>
    	- [x] bin-2b64 <mark>| **Pierre - Terminé -**| </mark>
     	- [x] b64-2bin <mark>| **Pierre - Terminé -**| </mark>
      	- [x] save <mark>| **Alex - Terminé** | </mark>
      	- [x] savepub <mark>| **Alex - Terminé** | </mark>
      	- [x] load <mark>| **Alex - Terminé** | </mark>
      	- [x] show <mark>| **Alex - Terminé** | </mark>
	- [ ] Gestion des clefs publiques des contacts de l’utilisateur (V2) : <mark>| | </mark>
		- [x] listcontacts <mark>|**Raf - Terminé -**| </mark>
  		- [x] addcontact <mark>|**Raf - Terminé -**| </mark>
    	- [ ] modifycontact <mark>| **Pierre** | </mark>
		- [ ] addkeys <mark>|**Pierre**| </mark>
  		- [ ] rmcontact <mark>|**Pierre**| </mark>
    	- [ ] rmkeys (étendre la fonction écrite dans le 1.1) <mark>| **Pierre** | </mark>
     	- [ ] save, load, show (étendre la fonction écrite dans le 1.1) <mark>| **Alex** | </mark>
		
- [ ] (Optionnel si on a du temps, à faire sur les phases 1 et 2) Gérer tous les cas d'erreurs possibles de fread, fwrite avec affichage de l'erreur, annulation de l'éxécution de la fct en cours sans couper le pgrm <mark>|  | </mark>

### Phase 4

En attente

- [ ] Gestion de l'interprète de commande :
	- [ ] Gestion des clefs de signature de l’utilisateur (V1.2) <mark>| | </mark>

### Phase 5
	
En attente

## Github (Obsolète, on reste sur la même branche vu qu'on a commencé comme ça)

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


