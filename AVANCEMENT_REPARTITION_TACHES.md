# Avancement du projet : Répartition

## Avancement du projet (PHASE 4-5 : DATE MAX = 08/12)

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

- [x] Création de l'interprète de commandes: 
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
	- [x] Gestion des clefs publiques des contacts de l’utilisateur (V2) : 
		- [x] listcontacts <mark>| ** Raf - Terminé -**| </mark>
  		- [x] addcontact <mark>|**Raf - Terminé -**| </mark>
    	- [x] modifycontact <mark>| **Pierre - Terminé** | </mark>
		- [x] addkeys <mark>|**Pierre - Terminé**| </mark>
  		- [x] rmcontact <mark>|**Pierre - Terminé**| </mark>
    	- [x] rmkeys (étendre la fonction écrite dans le 1.1) <mark>| **Pierre - Terminé** | </mark>
     	- [x] save, load, show (étendre la fonction écrite dans le 1.1) <mark>| **Pierre - Terminé** | </mark>
  

### Phase 4

- [x] Gestion des signatures et du SHA-256
    - [x] Calculer le digest SHA-256 d'un fichier <mark>|**Alex - Terminé** | </mark>
    - [x] Adapter la signature et la vérification pour utiliser le digest <mark>| **Alex - Terminé** | </mark>
    - [x] Gérer la signature d'un digest chiffré <mark>| **Alex - Terminé** | </mark>
    - [x] Tests de la Phase 4 <mark>| **Alex - Terminé** | </mark>
    - [X] Mettre à jour le README <mark>| **Alex - Terminé** | </mark>

### Phase 5
	
- [ ] Mise en place de la blockchain
    - [x] Créer les structures de données et initialiser la blockchain <mark>| **Pierre - Terminé** | </mark>
    - [x] Créer le bloc Genesis <mark>| **Pierre - Terminé** | </mark>
    - [x] Gérer la file de transactions <mark>| **Pierre - Terminé** | </mark>
    - [x] Calculer les hash SHA-256 et l'arbre de Merkle <mark>| **abnatta - Terminé** | </mark>
    - [x] Générer et miner les blocs <mark>| **abnatta - Terminé** | </mark>
    - [x] Vérifier l'intégrité de la blockchain <mark>| **abnatta - Terminé** | </mark>
    - [x] Gérer les comptes utilisateurs et les tokens <mark>| **Pierre - Terminé** | </mark>
    - [x] Faire le programme principal <mark>| **Pierre - Terminé** | </mark>
    - [ ] Tests de la Phase 5 <mark>| **Pierre - En cours** | </mark>

- [ ] Fonctionnalités supplémentaires
    - [x] Affichage de la blockchain et des blocs <mark>| **Pierre - abnatta** | </mark>
    - [ ] Recherche des clefs et de leurs propriétaires <mark>| **Pierre - abnatta** | </mark>
    - [x] Vérification de la révocation d'une clef <mark>| **Pierre - abnatta** | </mark>
    - [x] Gestion des événements de clefs <mark>| **Pierre - abnatta** | </mark>
  
## Github

Tout le monde travaille directement sur la branche principale `main`.

### Avant de commencer à travailler

Avant de commencer une nouvelle tâche, récupérer les dernières modifications du dépôt :

```sh
git pull
```

Cela permet d'éviter de travailler sur une ancienne version du projet.

### Avant de commit

Avant tout commit et push, supprimer les fichiers générés par la compilation et les tests :

```sh
make clean
```

Cela évite d'ajouter inutilement au dépôt les fichiers contenus dans les dossiers `obj`, `bin`, `fichiers` et `logs`.

### Commit et push

Une fois la tâche terminée et testée :

```sh
git status
git add .
git commit -m "Description des modifications"
git push
```

Il est préférable de faire des commits régulièrement plutôt qu'un seul gros commit contenant beaucoup de modifications.

### Que faire en cas de conflit

Si `git push` est refusé parce que le dépôt distant contient de nouvelles modifications, commencer par :

```sh
git pull
```

Si les modifications ne concernent pas les mêmes parties du projet, Git devrait normalement effectuer le merge automatiquement.

Si plusieurs personnes ont modifié les mêmes lignes ou les mêmes fonctions, un conflit peut apparaître. Il faut alors vérifier les deux versions et conserver les modifications nécessaires avant de valider le merge.

Une fois les conflits réglés :

```sh
git add .
git commit
git push
```

En cas de doute sur un conflit, ne pas supprimer ou remplacer directement une version avant d'avoir vérifié les modifications des autres membres du groupe.
