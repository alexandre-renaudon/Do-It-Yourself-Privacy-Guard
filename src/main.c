/// Programme principal du projet
/// Oriente vers l'interpreteur des phases 3-4 ou le registre de la phase 5

#include "./Phase3/phase3.h"
#include "./Phase5/phase5.h"

FILE *logfp;

int main(void)
{
    char choix[32];
    int continuer = 1;
    int codeRetour = 0;

    logfp = openFile("./logs/logfp.log", "w");

    while (continuer)
    {
        printf("\n=== Do It Yourself Privacy Guard ===\n"
               "1. Interpreteur des phases 3-4\n"
               "2. Registre de certification phase 5\n"
               "0. Quitter\n"
               "Choix : ");
        fflush(stdout);

        if (fgets(choix, sizeof(choix), stdin) == NULL)
        {
            if (ferror(stdin))
            {
                perror("Lecture du menu principal");
                codeRetour = 1;
            }
            break;
        }

        size_t longueur = strlen(choix);
        if (longueur > 0 && choix[longueur - 1] == '\n')
        {
            choix[--longueur] = '\0';
        }
        else if (!feof(stdin))
        {
            int caractere;
            while ((caractere = fgetc(stdin)) != '\n' && caractere != EOF)
                ;
            fprintf(stderr, "Choix trop long.\n");
            continue;
        }

        if (longueur > 0 && choix[longueur - 1] == '\r')
            choix[longueur - 1] = '\0';

        if (strcmp(choix, "0") == 0)
        {
            continuer = 0;
        }
        else if (strcmp(choix, "1") == 0)
        {
            interprete();
        }
        else if (strcmp(choix, "2") == 0)
        {
            if (!bouclePhase5(stdin, stdout, stderr))
            {
                fprintf(stderr, "La boucle de la phase 5 s'est terminee avec une erreur.\n");
                codeRetour = 1;
                continuer = 0;
            }
        }
        else
        {
            fprintf(stderr, "Choix invalide; entrez 0, 1 ou 2.\n");
        }
    }

    closeFile(logfp);
    return codeRetour;
}
