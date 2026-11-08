#include "utils.h"

//Fonctions d'ouverture et fermeture de fichier

FILE* openFile(const char *fileName, const char *mode) {
    FILE *f = fopen(fileName, mode);

    if (f == NULL)
    {
        perror(fileName);
        exit(1);
    }
    return f;
}

void closeFile(FILE* f){
    if(fclose(f) == EOF) {
        fprintf( stderr, "Erreur durant la fermeture du fichier");
        exit(2);
    }
    f = NULL;
}
