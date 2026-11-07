# Do It Yourself : Privacy Guard

## Equipe 1

**Noms:** GAUTIER - MESTRE - OUMAR BERDIJI - RENAUDON

## Utilisation du Makefile

Pour compiler le programme des phases 1 et 2, il suffit d'uiliser la commande **make phaseX** dans le cmd.

Le fichier executable en résultant se trouvera dans le dossier bin, sous le nom **phaseX**.

Pour compiler le programme principal (à partir de la phase 3), il faut utiliser **make** ou **make all** dans le cmd.

Le fichier executable en résultant se trouvera dans le dossier bin sous le nom **main**.

Pour nettoyer les dossiers et fichiers créés, c'est la commande **make clean** qui sera utilisée.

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
