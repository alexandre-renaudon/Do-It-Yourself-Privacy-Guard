# Do It Yourself : Privacy Guard

## Equipe 1

**Noms:** GAUTHIER Pierre - OUMAR BERDIJI Abnatta - RENAUDON Alexandre

## Guide de démarrage rapide

Toutes les commandes sont à lancer depuis la racine du dépôt. Le Makefile crée les dossiers nécessaires lorsqu'ils sont absents.

| Objectif | Commande | Résultat |
|---|---|---|
| Compiler l'application et tous les exécutables de test | `make all` | `bin/main` et les bancs de test de toutes les phases sont prêts |
| Compiler une phase et les exécutables nécessaires à ses tests | `make phaseX` (par exemple `make phase3`) | Les exécutables concernés sont placés dans `bin/` |
| Lancer le menu principal | `./bin/main` | Choix entre l'interpréteur, le registre Phase 5 et les tests |
| Exécuter les tests d'une phase ou toutes les phases | Depuis le menu principal, choisir `3. Tests des phases` | Le sous-menu lance les tests de la phase choisie, ceux de toutes les phases ou revient au menu précédent |

`make all` et `make phaseX` **compilent sans exécuter les tests**. Le programme principal et tous les exécutables sont placés dans `bin/`. Après `make all`, lancer `./bin/main`, puis sélectionner « Tests des phases » pour exécuter les tests d'une phase ou ceux de toutes les phases dans l'ordre.

Par défaut, les tests s'exécutent dans le terminal courant. Il est également possible de demander un nouveau terminal par phase ; cette option utilise `x-terminal-emulator` et nécessite un environnement de bureau Linux où un terminal graphique peut être ouvert. Dans ce mode, chaque terminal reste ouvert à la fin des tests et affiche leur code de sortie. Appuyer sur Entrée dans ce terminal le ferme et permet, lors du lancement des tests de toutes les phases, d'ouvrir le terminal suivant.

Les tests de chaque phase se terminent par une ligne normalisée, par exemple `BILAN_PHASE phase=3 status=OK passed=82 failed=0 total=82 exit_code=0`. Cette ligne ASCII fournit les mêmes champs pour les cinq phases et peut être extraite par un script.

Les tests peuvent aussi être lancés directement depuis un terminal :

```sh
./bin/phase1
./bin/phase2
./bin/phase3
./bin/phase4
./bin/phase5
```

Chaque exécutable lance les tests de sa phase. Pour la phase 3, `bin/phase3` teste l'interpréteur ; pour utiliser l'interpréteur de manière interactive, passer par `bin/main`.

### Application interactive

Pour compiler uniquement l'application principale, utiliser `make` ou `make all`, puis lancer :

```sh
./bin/main
```

Le menu propose l'interpréteur des phases 3–4, le registre de certification de la phase 5 et le sous-menu des tests. Après avoir quitté un module ou les tests, le menu principal réapparaît.

Depuis ce menu, choisir `1` pour l'interpréteur, `2` pour le registre de la phase 5, `3` pour les tests, ou `0` pour quitter l'application. La commande `quit` quitte l'interpréteur et ramène également au menu principal.

Les phases 1 et 2 n'ont pas de programme interactif autonome : `bin/phase1` et `bin/phase2` sont leurs bancs de tests. De même, `bin/phase4` est le banc de tests de la phase 4 ; ses fonctionnalités sont accessibles depuis l'interpréteur des phases 3–4.

### Repères rapides dans les menus

- **Interpréteur des phases 3–4 :** menu principal → `1`; saisir `quit` pour revenir au menu principal.
- **Registre Phase 5 :** menu principal → `2`; choisir `0` dans le menu du registre pour revenir au menu principal. Son sous-menu de consultation s'ouvre par `4`; choisir `0` pour revenir au menu du registre.
- **Tests :** menu principal → `3`; choisir une phase (`1` à `5`) ou les tests de toutes les phases (`6`), puis le mode d'exécution. Choisir `0` dans le sous-menu pour revenir au menu principal.

### Phase 5 : registre de certification

Dans le menu principal, choisir le registre de certification de la phase 5.

#### Parcours des menus

Depuis le menu principal de `./bin/main` :

1. Choisir `2. Registre de certification phase 5` pour entrer dans le registre.
2. Dans le menu du registre, choisir :
   - `1` pour soumettre une déclaration ou une révocation de clé ;
   - `2` pour miner le prochain bloc ;
   - `3` pour afficher l'état et les soldes ;
   - `4` pour ouvrir le sous-menu de consultation ;
   - `0` pour quitter le registre et revenir au menu principal.
3. Dans « Consultation du registre », choisir :
   - `1` pour afficher toute la blockchain ;
   - `2` pour afficher un bloc par numéro (le bloc genesis porte le numéro `0`) ;
   - `3` pour rechercher le propriétaire d'une clé ;
   - `4` pour afficher les clés d'un utilisateur ;
   - `5` pour vérifier si une clé est révoquée ;
   - `6` pour afficher la date de création d'une clé ;
   - `0` pour fermer la consultation et revenir au menu du registre.

Si des transactions sont en attente au moment de quitter le registre, choisir `1` pour miner les transactions avant de quitter, `2` pour les abandonner (les frais déjà débités ne sont pas remboursés), ou `0` pour annuler la sortie et revenir au menu du registre. Après avoir quitté le registre, le menu principal s'affiche de nouveau.

La boucle initialise les comptes `user1` à `user5` avec 100 tokens chacun et le compte `institution` avec 1000 tokens. Une demande de déclaration ou de révocation est envoyée à l'institution, coûte 10 tokens et est mise en file. Le minage traite au plus `MAXTX` demandes par bloc et verse 2 tokens au mineur choisi parmi les utilisateurs. Les demandes acceptées portent les codes `NCK`, `RCK`, `NSK` et `RSK`; l'émetteur fournit aussi son courriel et ses clés publiques, enregistrés dans la transaction.

Pour préparer uniquement la phase 5, lancer `make phase5`. Pour exécuter ses tests, lancer `./bin/phase5` ou les sélectionner dans le sous-menu de `./bin/main`.

**Persistance :** le choix du projet est de ne pas persister les données du registre. Les comptes et la blockchain ne sont pas sauvegardés sur disque. Ils sont réinitialisés au lancement du programme et à chaque fois que l'utilisateur choisit de nouveau le module Phase 5 depuis le menu principal après l'avoir quitté.

### Options et nettoyage

Par défaut, la compilation utilise les options d'optimisation `-O3 -DNDEBUG`. Pour compiler en mode débogage :

```sh
make clean
make DEBUG=yes phase3
```

Puis lancer `./bin/phase3` pour exécuter les tests. Les options de compilation ne déclenchent pas à elles seules la recompilation des fichiers objets déjà présents ; il faut donc nettoyer avant de changer de mode.

La cible `clean` supprime uniquement les objets compilés connus du Makefile et les exécutables de projet `bin/main` et `bin/phase1` à `bin/phase5`. Elle ne supprime aucun fichier ni dossier de `fichiers/` ou `logs/`, et préserve aussi les autres fichiers présents dans `obj/` ou `bin/`. Les sorties de tests présentes dans `fichiers/` et les journaux dans `logs/` restent donc sur disque après le nettoyage.

```sh
make clean
```

GMP doit être installé pour compiler le projet complet et les tests : plusieurs phases partagent des objets qui utilisent cette bibliothèque.

---

## Documentation détaillée et comptes rendus historiques

Les sections suivantes conservent les descriptions et bilans historiques des phases. Pour compiler et lancer le projet au quotidien, suivre le guide de démarrage rapide ci-dessus.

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

**Précision sur le format de `chiffrerTableau` :** le message en clair est bien un tableau d'octets (`uint8_t`), mais le résultat chiffré est un tableau de `uint64_t`. En effet, RSA calcule `c = m^E mod N` et le résultat peut être supérieur à 255 : un octet ne suffirait donc pas à le représenter sans perte. `dechiffrerTableau` reprend ces valeurs `uint64_t` et restitue les octets d'origine dans un tableau `uint8_t`. Le type de sortie diffère ainsi du format d'octets mentionné dans la formulation du sujet, afin de conserver intégralement les valeurs chiffrées.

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

La constante globale `MAX_PRIME` du header vaut actuellement `UINT32_MAX` pour les chemins de génération de clés qui utilisent GMP. La génération classique de la phase 1 (`genKeysRabin`), qui repose sur `uint64_t` pour les multiplications modulaires, doit rester sous une borne beaucoup plus faible. Les tests fonctionnels de cette phase utilisent donc leur propre borne `MAX_PRIME_PHASE1`, fixée à 10000. Le cahier des charges demande aussi de faire varier cette borne pour cerner le dépassement de capacité.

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
(Chiffres maintenant obsolètes ^^^)

Conclusion : une borne de 65535 garantit que le module reste inférieur à 2^32 si les nombres premiers générés restent strictement inférieurs à cette borne. Au-delà, des échecs apparaissent (observés à partir de 80000). Les tests fonctionnels utilisent la borne conservatrice de 10000, largement dans la zone sûre, avec un module N d'environ 10^8 au plus. Cette limite est propre aux opérations classiques de la phase 1 ; les chemins utilisant GMP peuvent utiliser la constante globale `MAX_PRIME`.

### Mise à jour : contrôles ajoutés à la génération RSA

Les résultats et limites décrits ci-dessus sont conservés comme compte rendu historique. Depuis, trois contrôles ont été ajoutés dans le générateur partagé des clés :

- **Respect de la borne :** quand la recherche d'un nombre premier par pas de 2 atteindrait la borne exclusive `max_prime`, ce parcours est abandonné et un nouveau candidat aléatoire est tiré. Le candidat retourné est donc toujours strictement inférieur à `max_prime`.
- **Primalité exacte :** le générateur ne se fie plus uniquement au test probabiliste de Rabin à base 2. Chaque candidat n'est accepté qu'après vérification par division exacte jusqu'à sa racine carrée entière. La condition de boucle est écrite sans calculer `d * d`, ce qui évite un débordement dans cette vérification.
- **Facteurs distincts :** `genKeysRabin` et `genKeysRabin_GMP` recommencent le tirage du second facteur s'il est égal au premier. Le test d'égalité est une condition de répétition explicite, et non une simple assertion qui pourrait être désactivée en compilation optimisée.

Ces règles garantissent que les facteurs retenus par ces générateurs sont deux nombres premiers distincts, chacun strictement inférieur à la borne fournie. Le test de la phase 1 vérifie aussi les facteurs de dix paires générées et le chiffrement/déchiffrement de tous les octets pour chaque paire.

Cette garantie porte sur la sélection des facteurs, pas sur toutes les tailles de clés ni sur tous les calculs RSA. En particulier, elle ne corrige pas le débordement dans `puissance_mod_n` relevé par `testMAXPRIME` lorsque la borne devient élevée : les échecs de ce test à partir de certaines valeurs restent un problème distinct. Les tests fonctionnels Phase 1 utilisent `MAX_PRIME_PHASE1 = 10000`, dans la plage sûre décrite plus haut.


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

La cible `make phase3` compile l'application principale et l'exécutable `bin/phase3` qui contient les tests de cette phase. Pour lancer les tests :

```sh
make phase3
./bin/phase3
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

Depuis la racine du dépôt, compiler puis lancer les tests unitaires :

```sh
make phase4
./bin/phase4
```

Le programme `bin/phase4` teste les fonctions de calcul, de signature et de vérification.

Les tests de l'intégration de phase 4 à l'interpréteur s'exécutent avec `bin/phase3`. L'interpréteur interactif se lance depuis `bin/main`.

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


## Phase 5 - Registre de certification

### Compilation et accès

Depuis la racine du dépôt, compiler l'application et les tests de la phase 5 avec :

```sh
make phase5
```

Le registre interactif est intégré à l'application principale : lancer `./bin/main`, puis choisir `2. Registre de certification phase 5`. En quittant le registre, l'utilisateur revient au menu principal. Le binaire `./bin/phase5` exécute les tests de cette phase ; il ne lance pas un second registre interactif.

### Fonctionnalités

Le code de la phase est regroupé dans `src/Phase5/phase5.c` et son API est déclarée dans `src/Phase5/phase5.h`. Le registre initialise cinq comptes utilisateur (`user1` à `user5`) et un compte `institution`. Chaque utilisateur reçoit 100 tokens et l'institution 1000 tokens. Les soldes et la blockchain sont en mémoire et ne sont pas persistés.

La blockchain commence par un bloc genesis vide et non miné. Les demandes de déclaration et de révocation sont validées puis placées dans une file FIFO ; elles ne sont inscrites dans l'historique qu'après minage. Les événements acceptés sont `NCK` et `RCK` pour les clés de chiffrement, `NSK` et `RSK` pour les clés de signature. Une demande coûte 10 tokens, débités au moment où elle est acceptée. Un bloc contient au plus `MAXTX` transactions et son mineur reçoit une récompense de 2 tokens. Les demandes sont revalidées au traitement ; si la création ou le minage du bloc échoue, les transactions du lot sont conservées dans la file et la récompense n'est pas versée. Les frais déjà débités à la soumission ne sont pas remboursés.

Chaque transaction est hachée et les transactions d'un bloc sont engagées dans une racine de Merkle. Le minage cherche un nonce satisfaisant la difficulté configurée ; la vérification d'intégrité contrôle les blocs, leurs liens, leurs hash, les racines de Merkle et les transactions.

Le sous-menu de consultation du registre, accessible par `4`, regroupe les consultations supplémentaires demandées pour cette phase :

- affichage de toute la blockchain ou d'un bloc par son numéro ;
- recherche du propriétaire d'une clé déclarée et non révoquée ;
- affichage des clés d'un utilisateur et de leur état ;
- vérification de l'état de révocation d'une clé ;
- consultation de la date de déclaration d'une clé.

La consultation s'appuie sur les événements minés ; les demandes encore en attente ne sont pas présentées comme des événements inscrits dans la blockchain. Pour quitter le registre avec des demandes en attente, l'utilisateur peut les miner, les abandonner ou annuler la sortie et revenir au menu du registre.

### Tests réalisés

Les tests de `tests/testsPhase5.c` couvrent :

- **Initialisation et file FIFO** : paramètres de la blockchain et du genesis, refus des entrées invalides, copie indépendante des transactions, ordre d'ajout et de retrait, libération des ressources.
- **Hash et intégrité** : calcul des identifiants de transaction et des hash de bloc, détection de données modifiées ou incohérentes.
- **Arbres de Merkle** : calcul des racines pour différents nombres de transactions et détection de racines qui ne correspondent pas au contenu.
- **Minage et création de blocs** : minage conforme à la difficulté, ajout de blocs liés à la chaîne, traitement par lots et conservation des transactions en cas d'échec.
- **Comptes et économie** : soldes initiaux, transferts, refus de débits invalides ou insuffisamment provisionnés, frais de demande et récompense de minage.
- **Règles du registre** : acceptation ou refus des déclarations et révocations selon le type de clé, son propriétaire et son état précédent, y compris les événements successifs en attente.
- **Consultation et boucle interactive** : affichage de la blockchain et d'un bloc, recherche de propriétaire, état de révocation, date de déclaration, clés par utilisateur, choix invalides, parcours des menus et sortie avec des transactions en attente.

Dernier résultat obtenu : **BILAN PHASE 5 : OK (138/138 tests réussis)**. Les messages d'erreur affichés pendant certains tests sont attendus : ils vérifient que l'intégrité rejette des données altérées ou que les entrées invalides sont refusées.