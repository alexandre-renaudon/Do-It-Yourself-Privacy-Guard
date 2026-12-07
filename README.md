# Do It Yourself : Privacy Guard

## Equipe 1

**Noms:** GAUTHIER - OUMAR BERDIJI - RENAUDON

## Utilisation du Makefile

Toutes les commandes ci-dessous sont à lancer depuis la racine du dépôt. Le Makefile crée les dossiers `obj`, `bin`, `fichiers` et `logs` lorsqu'ils sont nécessaires.

### Compiler et lancer les phases 1 et 2

Les cibles `phase1` et `phase2` compilent chacune leur programme de tests dans `bin`. Pour lancer ces tests après compilation :

```sh
make phase1
./bin/phase1

make phase2
./bin/phase2
```

### Compiler et lancer la phase 3

La cible `phase3-test` compile l'interpréteur et son programme de tests, puis lance automatiquement les tests :

```sh
make phase3-test
```

Pour compiler uniquement le programme principal, utiliser `make` ou `make all`. L'interpréteur s'exécute ensuite avec :

```sh
make
./bin/main
```

Le programme principal propose un menu permettant de lancer l'interpréteur des phases 3–4 ou le registre de certification de la phase 5. Après avoir quitté l'un de ces modules, le menu principal est de nouveau affiché.

Dans le registre de la phase 5, il est possible de soumettre une déclaration ou une révocation de clé, de miner les transactions en attente et de consulter les soldes. Le sous-menu « Consultation du registre » permet aussi d'afficher toute la blockchain ou un bloc, de rechercher le propriétaire d'une clé, de lister les clés d'un utilisateur, de vérifier une révocation et de consulter la date de création. En quittant avec des transactions en attente, le programme demande s'il faut les miner ou confirmer leur abandon.

### Compiler et lancer les tests de la phase 4

La cible `phase4` compile le programme de tests des fonctions de signature et de SHA-256. Pour lancer ces tests :

```sh
make phase4
./bin/phase4
```

Les tests des commandes de phase 4 intégrées à l'interpréteur sont également exécutés avec :

```sh
make phase3-test
```

### Phase 5 : registre de certification

La boucle initialise les comptes `user1` à `user5` avec 100 tokens chacun et le compte `institution` avec 1000 tokens. Une demande de déclaration ou de révocation est envoyée à l'institution, coûte 10 tokens et est mise en file. Le minage traite au plus `MAXTX` demandes par bloc et verse 2 tokens au mineur choisi parmi les utilisateurs. Les demandes acceptées portent les codes `NCK`, `RCK`, `NSK` et `RSK`; l'émetteur fournit aussi son courriel et ses clés publiques, enregistrés dans la transaction.

Pour compiler et lancer la suite de tests de la phase 5 :

```sh
make phase5-test
```

**Persistance :** le choix du projet est de ne pas persister les données du registre. Les comptes et la blockchain ne sont pas sauvegardés sur disque. Ils sont réinitialisés au lancement du programme et à chaque fois que l'utilisateur choisit de nouveau le module Phase 5 depuis le menu principal après l'avoir quitté.

### Options et nettoyage

Par défaut, la compilation utilise les options d'optimisation `-O3 -DNDEBUG`. Pour compiler en mode débogage :

```sh
make clean
make DEBUG=yes phase3-test
```

Les options de compilation ne déclenchent pas à elles seules la recompilation des fichiers objets déjà présents ; il faut donc nettoyer avant de changer de mode.

La cible `clean` supprime les fichiers objets et les fichiers présents dans `bin`, `fichiers` et `logs`, puis tente de supprimer ces dossiers. **Les fichiers personnels placés dans `fichiers` ou `logs` seront donc supprimés.** Pour nettoyer :

```sh
make clean
```

Les phases 2 et 3 sont liées avec GMP ; cette bibliothèque doit être installée pour pouvoir les compiler.

## Phase 1 - Bilan des tests et valeurs de MAX_PRIME

Ce README présente le travail réalisé pour la phase 1.0 du projet RSA, ainsi que le bilan demandé au point 7 du cahier des charges : valeur de MAXPRIME et exhaustivité des tests.


1. TRAVAIL RÉALISÉ

Le code fourni (rsa_tools.c, bezout.c, other_base64.c et le header rsa_common_header.h) permet de générer des nombres premiers, de calculer les coefficients de Bézout et de créer une paire de clés RSA avec genKeysRabin. Nous avons écrit, dans le fichier phase1.c, les fonctions qui utilisent ces clés :

- afficherCle affiche l'exposant E et le module N d'une clé en hexadécimal.
- sauverCles écrit les deux clés (publique puis privée) dans un fichier texte, une clé par ligne, sous la forme « E N » en hexadécimal. chargerCles relit ce fichier et remplit la paire de clés.
- chiffrerCaractere chiffre un octet avec la clé publique (c = m^E mod N) et dechiffrerCaractere le déchiffre avec la clé privée. Les deux utilisent puissance_mod_n.
- chiffrerTableau et dechiffrerTableau appliquent ces opérations à un tableau d'octets.
- chiffrerFichier lit un fichier octet par octet, chiffre chaque octet et écrit le résultat sur 8 octets (un uint64_t) dans le fichier de sortie. dechiffrerFichier fait l'opération inverse. Le fichier chiffré est donc 8 fois plus gros que l'original.
- fichierVersBase64 et base64VersFichier convertissent un fichier en Base64 et inversement, à l'aide de base64_encode et base64_decode.

Les fonctions d'ouverture et de fermeture de fichiers (openFile et closeFile, dans utils.c) sont utilisées partout et arrêtent le programme avec un message d'erreur si un fichier ne peut pas être ouvert.


2. COMPILATION ET EXÉCUTION

Le programme affiche [OK] ou [ECHEC] pour chaque test. Les clés étant tirées au hasard, les résultats chiffrés (nombre d'échecs de MAXPRIME par exemple) varient un peu d'une exécution à l'autre.

3. TESTS RÉALISÉS (POINTS 2 À 5 DU CAHIER DES CHARGES)

Point 2, affichage des clés en hexadécimal : le programme affiche la clé publique et la clé privée générées avec afficherCle.

Point 3, main de test qui génère et affiche une paire de clés : la fonction testPhase10 génère une paire avec genKeysRabin puis l'affiche.

Point 4, sauvegarde et chargement : la paire est sauvegardée dans un fichier avec sauverCles, rechargée avec chargerCles, puis les quatre valeurs (E et N de chaque clé) sont comparées. Résultat : [OK].

Point 5, chiffrement et déchiffrement d'un caractère avec plusieurs paires de clés : le test génère 10 paires de clés différentes. Pour chacune, il chiffre puis déchiffre les 256 valeurs d'octet possibles (de 0 à 255), soit 2560 opérations. Comme un caractère UTF-8 est composé d'un ou plusieurs octets, ce test couvre tous les caractères, y compris les caractères accentués. Un dernier test montre le cas du caractère 'A', chiffré puis déchiffré. Résultat : [OK], aucune erreur.

Test de Bézout : bezoutRSA est appelée à chaque génération de clés pour calculer l'exposant privé U tel que C*U + M*V = 1. Pour chaque appel, le programme écrit dans le journal ./logs/logfp.log les valeurs de U, V, C et M, ainsi que la vérification de (C*U + M*V) modulo M, qui doit valoir 1. Cela prouve que C et U sont inverses modulo M, condition nécessaire au déchiffrement. Sur une exécution complète du programme (1 + 10 + 600 générations de clés), bezoutRSA est appelée 611 fois. Dans tous les cas, le plus grand diviseur commun r vaut 1 et la vérification donne 1. Dans environ les deux tiers des cas, le coefficient U calculé est d'abord négatif : bezoutRSA lui ajoute alors M jusqu'à dépasser 2. C'est pourquoi on voit dans le journal de très grandes valeurs comme 18446744073709551615 : ce sont des nombres négatifs (ici -1) stockés dans un entier non signé de 64 bits, ce qui reste cohérent modulo 2^64.


4. VALEUR DE MAXPRIME (POINT 6 ET BILAN DU POINT 7)

MAXPRIME (la constante MAX_PRIME du header, fixée à 10000) est la borne maximale utilisée pour tirer les deux nombres premiers p et q dont le produit donne le module N = p * q. Le cahier des charges demande de la modifier pour cerner le dépassement de capacité des uint64.

Pour cela, la fonction testMAXPRIME génère 100 paires de clés pour chacune des valeurs 60000, 65000, 70000, 80000, 100000 et 150000. À chaque essai, elle chiffre le caractère 'A' avec la clé publique, le déchiffre avec la clé privée et compte un échec si on ne retrouve pas 'A'.

Résultats obtenus (100 essais par valeur) :

   MAXPRIME = 60000  : 0 échec sur 100
   MAXPRIME = 65000  : 0 échec sur 100
   MAXPRIME = 70000  : 0 échec sur 100
   MAXPRIME = 80000  : 5 échecs sur 100
   MAXPRIME = 100000 : 22 échecs sur 100
   MAXPRIME = 150000 : 48 échecs sur 100

Les clés étant aléatoires, d'autres lancements donnent des valeurs proches : par exemple 15 à 17 échecs pour 100000 et 45 à 46 pour 150000.

Interprétation : il n'y a aucun échec jusqu'à 70000, puis le nombre d'échecs augmente vite avec MAXPRIME. Cela vient d'un dépassement de capacité dans le calcul de puissance_mod_n, qui calcule (a * a) % n avec des entiers de 64 bits : le produit atteint presque N au carré. Dès que N dépasse environ 2^32 (4,29 milliards), ce produit dépasse 2^64 et le résultat est faux. Comme N = p * q, on est certain que N reste inférieur à 2^32 quand p et q sont tous les deux inférieurs à 2^16 = 65536.

Cette explication est cohérente avec les mesures. Si p et q sont tirés au hasard sous une borne MAXPRIME, la proportion de paires dont le produit dépasse 2^32 est d'environ 1 % pour 70000, 6 % pour 80000, 21 % pour 100000 et 49 % pour 150000, ce qui correspond bien aux 0, 5, 22 et 48 échecs observés. Le zéro obtenu à 70000 n'est donc pas une garantie : avec seulement 100 essais, on peut ne pas voir un taux d'erreur d'environ 1 %.

Conclusion : la valeur maximale de MAXPRIME qui garantit l'absence de dépassement est 65535. Au-delà, des échecs apparaissent (observés à partir de 80000). La valeur de 10000 fixée dans le header reste largement dans la zone sûre, avec un module N d'au plus 10^8 : c'est elle qu'utilisent les autres tests de la phase 1.


5. EXHAUSTIVITÉ DES TESTS (POINT 7)

Les tests couvrent les points suivants :
- toutes les valeurs d'octet possibles (0 à 255) sont testées en chiffrement et en déchiffrement, sur 10 paires de clés différentes ;
- la sauvegarde et le rechargement des clés sont vérifiés champ par champ ;
- le calcul de Bézout est vérifié à chaque génération de clés (611 vérifications par exécution) ;
- l'effet de la taille de MAXPRIME est mesuré sur 6 valeurs, avec 100 essais chacune ;
- les caractères accentués, qui occupent plusieurs octets en UTF-8, sont couverts par le test sur les 256 octets.

Il n'est pas possible de tester toutes les paires de clés possibles. Les tests reposent donc sur des tirages aléatoires et sur un nombre limité d'essais : ils montrent le bon fonctionnement et la tendance en fonction de MAXPRIME, et peuvent être relancés autant de fois que nécessaire pour renforcer la confiance dans les résultats.


6. TESTS DES PHASES SUIVANTES

Le même programme de test exécute aussi les tests des phases 1.1 (chiffrement de tableaux), 1.2 (chiffrement de fichiers) et 1.3 (Base64). Lors de nos exécutions, ils sont tous réussis : BILAN PHASE 1.1 : OK (7/7), BILAN PHASE 1.2 : OK (4/4) et BILAN PHASE 1.3 : OK (6/6). Leur bilan détaillé appartient aux livrables de ces phases.


7. CONCLUSION

La phase 1.0 est réalisée : les clés sont générées, affichées, sauvegardées et rechargées, le calcul de Bézout est vérifié à chaque génération de clés, et le chiffrement et le déchiffrement fonctionnent pour tous les octets sur 10 paires de clés. Le test de MAXPRIME met en évidence la limite des uint64 : il faut garder MAXPRIME inférieur ou égal à 65535 pour éviter le dépassement dans puissance_mod_n.


## Phase 2 - Bilan des tests

### Compilation et exécution

Depuis la racine du dépôt, compiler puis lancer les tests avec :

```sh
make phase2
./bin/phase2
```

Le programme affiche le résultat de chaque cas avec `[OK]` ou `[ECHEC]`. La génération de clés étant aléatoire, les valeurs des blocs et les résultats numériques affichés peuvent varier d'une exécution à l'autre.

### Tests réalisés

Les tests de `tests/testsPhase2.c` vérifient les fonctionnalités de la phase 2 :

- **Puissance modulaire GMP** : 10 comparaisons entre `puissance_mod_n_gmp` et le calcul de référence.
- **Chiffrement et déchiffrement d'un bloc** : 6 valeurs, incluant 0, 1, 2, 42 et des valeurs proches du module.
- **Chiffrement et déchiffrement de fichiers** : 4 messages de 1, 4, 5 et 9 octets, pour couvrir les blocs incomplets comme les blocs complets.
- **Échange d'une clé publique** : sauvegarde puis chargement d'une clé en Base64, avec comparaison de l'exposant et du module.
- **Conversion Base64** : 5 fichiers (données texte, tailles différentes et octets binaires) convertis en Base64 puis reconvertis, avec vérification des octets obtenus.
- **Entrées invalides** : 4 vérifications portant sur un Base64 mal formé, la préservation du fichier de sortie en cas d'échec, un chiffré tronqué et l'absence de fichier déchiffré partiel.

Lors de la dernière exécution, les 35 résultats affichés étaient `[OK]`. Les deux messages d'erreur concernant le Base64 invalide et le chiffré tronqué sont attendus : ils correspondent aux cas négatifs du dernier groupe de tests.

## Phase 3 - Interpréteur et annuaire de clés

### Compilation et exécution des tests

La cible suivante compile l'interpréteur et le programme de tests, puis lance automatiquement les tests :

```sh
make phase3-test
```

Le résultat est affiché sous la forme d'un bilan global `[OK]` ou `[ECHEC]`.

### Tests réalisés

`tests/testsPhase3.c` exerce l'interpréteur par des suites de commandes et vérifie les sorties, les fichiers créés et certains aller-retours :

- **Aide et commandes** : présence des commandes et de leur syntaxe dans l'aide, commandes inconnues, lignes vides et mauvais nombres d'arguments.
- **Clés globales** : création, listage, affichage, suppression, refus des identifiants en double et des types invalides.
- **Contacts** : création, affichage, recherche par identifiant ou nom, modification et suppression.
- **Clés de contact** : ajout et refus d'un doublon, puis utilisation d'une clé de contact pour afficher, exporter, chiffrer, déchiffrer et supprimer cette clé.
- **Chiffrement et conversions** : comparaison du fichier déchiffré avec l'original, refus d'une clé de signature pour le chiffrement, et aller-retour du fichier chiffré par Base64.
- **Persistance** : sauvegarde puis rechargement de clés et de contacts, détection des doublons, refus d'une sauvegarde mal formée sans import partiel.
- **Signature** : acceptation d'une signature produite pour un message, rejet d'une signature invalide et refus de signer un fichier vide.
- **Autres commandes** : création de fichiers de requête `certify` et `revoke`, et sauvegarde d'une clé publique.
- **Erreurs et saisies interrompues** : fichiers absents, échecs d'ouverture, EOF dans l'interpréteur et les menus, choix invalide et contact inexistant. Les tests vérifient que l'interpréteur ne s'arrête pas prématurément.

Dernier résultat obtenu : **BILAN PHASE 3 : OK (82/82 tests réussis)**.

La commande `save` protège désormais le fichier par les droits système POSIX `0600` : seul le propriétaire du fichier peut le lire ou le modifier. Il reste stocké en texte clair ; cette protection ne protège donc pas contre le propriétaire lui-même, `root`, ou un accès au support de stockage depuis un autre système. Le test vérifie que des droits plus ouverts sur un fichier existant sont également ramenés à `0600`.


## Phase 4 - Signatures et SHA-256

### Compilation et exécution des tests

Depuis la racine du dépôt :

```sh
make phase4
./bin/phase4
make phase3-test
```

Le programme `bin/phase4` teste les fonctions de calcul, de signature et de vérification. La cible `phase3-test` teste leur utilisation depuis l'interpréteur.

### Fonctionnalités et commandes

Les fonctions de calcul sont regroupées dans `src/Phase4/phase4.c`. Les commandes qui les utilisent sont intégrées à l'interpréteur dans `src/Phase3/phase3.c`.

Le digest SHA-256 est calculé sur les octets du fichier, clair ou chiffré. Son résultat de 32 octets est représenté par 64 caractères hexadécimaux.

Pour utiliser les commandes, lancer le programme principal :

```sh
make
./bin/main
```

Sélectionner ensuite le module de l'interpréteur des phases 3–4 dans le menu principal.

Les commandes disponibles sont :

- `sha256 <fileIn>` : affiche le digest SHA-256 du fichier.
- `signtext <fileIn> <keyid> <fileOut>` : signe le digest avec une clé privée personnelle de type `sign` et enregistre la signature en Base64.
- `verifysign <fileIn> <fileSign> <keyid|idcontact/idclef>` : vérifie une signature en Base64 avec une clé publique de type `sign`.
- `signcrypt <fileIn> <digestBin> <signatureBin> <cleCrypt> <cleSign>` : chiffre le digest avec une clé publique de chiffrement, puis le signe avec une clé privée de signature. Les deux fichiers de sortie sont binaires.
- `verifycrypt <fileIn> <signatureBin> <cleSign> <cleCrypt>` : vérifie la signature avec la clé publique du signataire, déchiffre le digest avec la clé privée du destinataire et le compare au digest recalculé du fichier.

Les clés sont créées avec `newkeys <keyid> <crypt|sign>`. Utiliser deux paires distinctes pour le chiffrement et la signature.

Les clés publiques des contacts sont accessibles avec la syntaxe `idcontact/idclef`. Les opérations de signature et de déchiffrement utilisent les clés privées personnelles.

### Tests réalisés

Les tests de `tests/testsPhase4.c` vérifient :

- **Calcul du digest** : texte `abc`, fichier vide, données binaires, fichier dépassant 1024 octets et refus d'un fichier absent.
- **Signature du digest** : création, vérification valide, refus d'une mauvaise clé publique, d'un fichier modifié et d'une signature tronquée.
- **Digest chiffré et signé** : création, vérification valide, refus des mauvaises clés, d'un message modifié et d'une signature tronquée.

Le groupe ajouté à `tests/testsPhase3.c` vérifie les commandes depuis l'interpréteur, l'utilisation des clés publiques des contacts, le refus des opérations nécessitant leurs clés privées et la poursuite de l'interpréteur après les erreurs.

Derniers résultats obtenus :

- **Tests des fonctions de phase 4 : 16/16 réussis.**
- **Tests de l'interpréteur : 82/82 réussis**, dont 10 contrôles ajoutés pour la phase 4.

Le message d'erreur concernant le fichier absent est attendu : il correspond à un test de refus.