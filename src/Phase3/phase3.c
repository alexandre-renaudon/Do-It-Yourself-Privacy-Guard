#include "phase3.h"

FILE* logfp ;

typedef struct keys_s {
    char* keyId;
    char* type;
    keyPair_t paireCle;
}keys_t;


static FILE* fichierCharge = NULL;

static void listKeys(const char* keyId) {
    if (keyId == NULL) {

    }
}

void interprete() {
    char entree_usr [50];
    char* tab_args[4];
    char* arg;
    int taille;
    //keys_t* tab_keys = malloc(sizeof(keys_t));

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
        while ((arg = strtok(entree_usr, "\t"))!= NULL && taille < 4) {
            tab_args[taille] = arg;
            taille ++;
        }

        if ((taille == 1 || taille == 2) && strcmp(tab_args[0], "listkeys") == 0) {
            if (taille == 1) listKeys(NULL);
            else listKeys(tab_args[2]);
        }


    } while (taille == 0 || strcmp(tab_args[0], "quit") != 0);

    printf("Fermeture du programme...\n");
}
