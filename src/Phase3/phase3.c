#include "phase3.h"

///Structures de liste chainées

typedef struct cles_s {
    char* keyId;
    char* type;
    keyPair_t paireCle;
    struct cles_s *suivant;
    struct cles_s *precedent;
}cles_t;

typedef struct liste_cles_s {
    cles_t* sentinelle;
    unsigned int nb_elem;
}liste_cles_t;

///Fonctions sur liste

static liste_cles_t* creerListe () {
    liste_cles_t* listeCles = malloc(sizeof(liste_cles_t));
    listeCles->sentinelle = malloc(sizeof(cles_t));
    listeCles->sentinelle->suivant = listeCles->sentinelle->precedent = listeCles->sentinelle;
    listeCles->nb_elem = 0;
    return listeCles;
}

static cles_t* creerCleValeur(char* keyId, char* type,keyPair_t nouvellesCles) {
    cles_t* ajout = malloc(sizeof(cles_t));
    ajout->keyId = malloc(strlen(keyId) + 1);
    ajout->type = malloc(strlen(type) + 1);

    if (ajout->keyId == NULL || ajout->type == NULL) {
        free(ajout->keyId);
        free(ajout->type);
        free(ajout);
        return NULL;
    }

    strcpy(ajout->keyId, keyId);
    strcpy(ajout->type, type);
    ajout->paireCle = nouvellesCles;
    ajout->precedent = NULL;
    ajout->suivant = NULL;
    return ajout;
}

static void libererListe(liste_cles_t* listeCle) {
    cles_t* e = listeCle->sentinelle->suivant;

    while (e != listeCle->sentinelle) {
        cles_t* tmp = e->suivant;
        free(e->keyId);
        free(e->type);
        free(e);
        e = tmp;
    }

    free(listeCle->sentinelle);
    free(listeCle);
    listeCle = NULL;
}

///Fonction sur les commandes user

static void listKeys(const liste_cles_t* listeCles, const char* keyId) {
    if (listeCles->nb_elem == 0) {
        fprintf(stdout, "Aucune clef chargee dans le programme.\n");
        return;
    }

    unsigned int i = 0;

    if (keyId == NULL) {
        for (cles_t *it = listeCles->sentinelle->suivant; i < listeCles->nb_elem; it = it->suivant) {
            fprintf(stdout, "keyid : %s | type : %s\n", it->keyId, it->type);
            ++i;
        }
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    while(i < listeCles->nb_elem && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
        ++i;
    }

    if (i < listeCles->nb_elem)
        fprintf(stdout, "keyid : %s | type : %s\n", it->keyId, it->type);
    else
        fprintf(stdout, "Le keyid : %s n'existe pas\n", keyId);

    return;
}

static void rmkeys(liste_cles_t* listeCles, const char* keyId) {
    if (listeCles->nb_elem == 0) {
        fprintf(stdout, "Aucune clef chargee dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;
    unsigned int i = 0;

    while(i < listeCles->nb_elem && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
        ++i;
    }

    if (i == listeCles->nb_elem) {
        fprintf(stdout, "Le keyid : %s n'existe pas\n", keyId);
    } else {
        it->suivant->precedent = it->precedent;
        it->precedent->suivant = it->suivant;
        free(it);
        --(listeCles->nb_elem);
        fprintf(stdout, "Le keyid : %s a ete supprime de la liste\n", keyId);
    }

}

static void newkeys(liste_cles_t* listeCles, char* keyId, char* type) {
    if (strcmp(type, "crypt") != 0 && strcmp(type, "sign") != 0) {
        fprintf(stdout, "Le type entré est invalide (type souhaités : \"crypt\" ou \"sign\").\n");
        return;
    }

    cles_t *it;
    for(it = listeCles->sentinelle->suivant; it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0; it = it->suivant);

    if (it != listeCles->sentinelle) {
        fprintf(stdout, "L'identificateur : %s existe déjà dans l'annuaire.\n", keyId);
        return;
    }

    keyPair_t nouvellePaireCles;
    genKeysRabin_GMP(&nouvellePaireCles.pubKey, &nouvellePaireCles.privKey, MAX_PRIME);
    cles_t* nouvelleCle = creerCleValeur(keyId, type, nouvellePaireCles);

    if (nouvelleCle == NULL) {
        fprintf(stderr, "Erreur lors de la création de l'entrée d'annuaire.\n ");
        return;
    }

    cles_t* tmp = it->precedent;
    it->precedent = nouvelleCle;
    nouvelleCle->suivant = it;
    nouvelleCle->precedent = tmp;
    tmp->suivant = nouvelleCle;
    ++(listeCles->nb_elem);

    fprintf(stdout, "Valeurs ajoutées à l'annuaire.\n");
}

static void crypt(const char *fileIn, const char *fileOut, const char *keyId, const liste_cles_t* listeCles) {
    /// \brief chiffre un fichier en utilisant la clef publique de la paire associee au keyId (type doit etre "crypt")
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune clé chargée dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    while (it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == listeCles->sentinelle) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "crypt") != 0) {
        fprintf(stderr, "La clef associée au keyid : %s n'est pas de type 'crypt'\n", keyId);
        return;
    }

    chiffrageBlocFichier(fileIn, fileOut, it->paireCle.pubKey);
}

static void uncrypt(const char *fileIn, const char *fileOut, const char *keyId, const liste_cles_t* listeCles) {
    /// \brief dechiffre un fichier en utilisant la clef privee de la paire associee au keyId (type doit être "crypt")
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune clé chargée dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    while (it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == listeCles->sentinelle) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "crypt") != 0) {
        fprintf(stderr, "La clef associée au keyid : %s n'est pas de type 'crypt'\n", keyId);
        return;
    }

    dechiffrage_bloc_fichier(fileIn, fileOut, it->paireCle.privKey);
}

static void bin2b64(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'bin-2b64' : convertit un fichier binaire en fichier Base64
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entrée et de sortie requis.\n");
        return;
    }

    // Appel de votre fonction de conversion
    conversion_binaire_chiffre_vers_base64(fileIn, fileOut);

    fprintf(stdout, "Conversion du fichier binaire '%s' vers Base64 '%s' effectuée.\n", fileIn, fileOut);
}

static void b642bin(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'b64-2bin' : convertit un fichier Base64 en fichier binaire
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entrée et de sortie requis.\n");
        return;
    }

    // Appel de votre fonction de conversion
    conversion_base64_vers_binaire_chiffre(fileIn, fileOut);

    fprintf(stdout, "Conversion du fichier Base64 '%s' vers binaire '%s' effectuée.\n", fileIn, fileOut);
}

///Fonction principale de l'interprète

void interprete() {
    char entree_usr [200];
    char* tab_args[4];
    char* arg;
    int taille;
    liste_cles_t* listeCles = creerListe();

    do {
        taille = 0;
        printf("IT> ");

        //Récupération de l'entrée utilisateur
        fgets(entree_usr, 200, stdin);
        char* position_newline = strchr(entree_usr, '\n');
        if (position_newline != NULL)
            *position_newline = '\0';
        else
            while(getchar() != '\n' );

        //Séparation de l'entrée en commande arg arg ...
        arg = strtok(entree_usr, " ");
        while (arg!= NULL && taille < 4) {
            tab_args[taille] = arg;
            taille ++;
            arg = strtok(NULL, " ");
        }

        //Connexion des commandes avec les différentes fonctions
        if ((taille == 1 || taille == 2) && strcmp(tab_args[0], "listkeys") == 0) {
            if (taille == 1) listKeys(listeCles, NULL);
            else listKeys(listeCles, tab_args[1]);
        }
        else if (taille == 2 && strcmp(tab_args[0], "rmkeys") == 0)rmkeys(listeCles, tab_args[1]);
        else if (taille == 3 && strcmp(tab_args[0], "newkeys") == 0) newkeys(listeCles, tab_args[1], tab_args[2]);
        else if (taille == 4 && strcmp(tab_args[0], "crypt") == 0) {
            crypt(tab_args[1], tab_args[2], tab_args[3], listeCles);
        } else if (taille == 4 && strcmp(tab_args[0], "uncrypt") == 0) {
            uncrypt(tab_args[1], tab_args[2], tab_args[3], listeCles);
        } else if (taille == 3 && strcmp(tab_args[0], "bin-2b64") == 0) {
            bin2b64(tab_args[1], tab_args[2]);
        } else if (taille == 3 && strcmp(tab_args[0], "b64-2bin") == 0) {
            b642bin(tab_args[1], tab_args[2]);
        } else if (taille > 0 && strcmp(tab_args[0], "quit") != 0) {
            fprintf(stderr, "Commande invalide\n");
        }
    } while (taille == 0 || strcmp(tab_args[0], "quit") != 0);

    printf("Fermeture du programme...\n");

    libererListe(listeCles);
}
