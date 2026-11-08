#include "phase3.h"

FILE* logfp ;

typedef struct cles_s {
    char* keyId;
    char* type;
    keyPair_t paireCle;
    struct cles_s *suivant;
}cles_t;

typedef struct liste_cles_s {
    cles_t* premier;
}liste_cles_t;

static FILE* fichierCharge = NULL;

static void listKeys(liste_cles_t listeCles, const char* keyId) {
    if (listeCles.premier == NULL) {
        fprintf(stdout, "Aucune clé chargée dans le programme.\n");
        return;
    }

    if (keyId == NULL) {
        for (cles_t *it = listeCles.premier; it != NULL; it = it->suivant) {
            fprintf(stdout, "keyid : %s | type : %s\n", it->keyId, it->type);
        }
        return;
    }

    cles_t *it = listeCles.premier;

    while(it != NULL && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it != NULL)
        fprintf(stdout, "keyid : %s | type : %s\n", it->keyId, it->type);
    else
        fprintf(stdout, "Le keyid : %s n'existe pas\n", keyId);

    return;
}

static void crypt(const char *fileIn, const char *fileOut, const char *keyId, liste_cles_t listeCles) {
    /// \brief chiffre un fichier en utilisant la clé publique associée au keyId
    cles_t *it = listeCles.premier;

    while(it != NULL && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == NULL) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "public") != 0) {
        fprintf(stderr, "La clef associée au keyid : %s n'est pas une clef publique\n", keyId);
        return;
    }

    chiffrageBlocFichier(fileIn, fileOut, it->paireCle.pubKey);
}

static void uncrypt(const char *fileIn, const char *fileOut, const char *keyId, liste_cles_t listeCles) {
    /// \brief dechiffre un fichier en utilisant la clef privee associee au keyId
    cles_t *it = listeCles.premier;

    while(it != NULL && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == NULL) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "private") != 0) {
        fprintf(stderr, "La clef associée au keyid : %s n'est pas une clef privée\n", keyId);
        return;
    }

    dechiffrage_bloc_fichier(fileIn, fileOut, it->paireCle.privKey);
}

void interprete() {
    char entree_usr [50];
    char* tab_args[4];
    char* arg;
    int taille;
    liste_cles_t liste_cles = {NULL};

    do {
        taille = 0;
        printf("IT> ");

        //Récupération de l'entrée utilisateur
        fgets(entree_usr, 25, stdin);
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
            if (taille == 1) listKeys(liste_cles, NULL);
            else listKeys(liste_cles, tab_args[1]);
        } else if (taille == 4 && strcmp(tab_args[0], "crypt") == 0) {
            crypt(tab_args[1], tab_args[2], tab_args[3], liste_cles);
        } else if (taille == 4 && strcmp(tab_args[0], "uncrypt") == 0) {
            uncrypt(tab_args[1], tab_args[2], tab_args[3], liste_cles);
        } else if (strcmp(tab_args[0], "quit") != 0) {
            fprintf(stderr, "Commande invalide\n");
        }


    } while (taille == 0 || strcmp(tab_args[0], "quit") != 0);

    printf("Fermeture du programme...\n");
}
