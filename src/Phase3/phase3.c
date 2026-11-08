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
        }


    } while (taille == 0 || strcmp(tab_args[0], "quit") != 0);

    printf("Fermeture du programme...\n");
}
