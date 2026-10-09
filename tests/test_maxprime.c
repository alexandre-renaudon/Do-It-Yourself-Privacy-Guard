#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

#include "../src/outils/rsa_common_header.h"
#include "../src/Phase1/phase1.h"

int main(void)
{
    srand(time(NULL));

    /*
     * Les logs internes de génération des clés sont envoyés
     * dans un fichier pour ne pas polluer le terminal.
     */
    logfp = fopen("maxprime_logs.txt", "w");

    if (logfp == NULL)
    {
        perror("erreur ouverture fichier de log");
        exit(1);
    }

    uint64_t valeursMax[] = {
        60000,
        65000,
        70000,
        80000,
        100000,
        150000
    };

    int nbValeurs = sizeof(valeursMax) / sizeof(valeursMax[0]);
    int nbEssais = 100;

    printf("===== TEST MAXPRIME =====\n\n");

    for (int i = 0; i < nbValeurs; i++)
    {
        int nbEchecs = 0;

        for (int j = 0; j < nbEssais; j++)
        {
            rsaKey_t pubKey;
            rsaKey_t priKey;

            genKeysRabin(
                &pubKey,
                &priKey,
                valeursMax[i]
            );

            uint8_t original = 'A';

            uint64_t chiffre =
                chiffrerCaractere(original, pubKey);

            uint8_t resultat =
                dechiffrerCaractere(chiffre, priKey);

            if (original != resultat)
            {
                nbEchecs++;
            }
        }

        printf(
            "MAXPRIME = %llu : %d echecs sur %d\n",
            (unsigned long long) valeursMax[i],
            nbEchecs,
            nbEssais
        );
    }

    fclose(logfp);

    return 0;
}