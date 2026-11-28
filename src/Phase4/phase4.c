#include "phase4.h"

int calculerSHA(const char *nomFichier, char digestHex[SHA256_BLOCK_SIZE * 2 + 1])
{
    if (nomFichier == NULL || digestHex == NULL)
    {
        fprintf(stderr, "Erreur : nom de fichier ou tableau de sortie invalide.\n");
        return 0;
    }

    digestHex[0] = '\0';

    FILE *fichier = fopen(nomFichier, "rb");
    if (fichier == NULL)
    {
        perror("Erreur lors de l'ouverture du fichier");
        return 0;
    }

    uint8_t buffer[1024];
    size_t nbLus;
    SHA256_CTX ctx;
    sha256_init(&ctx);

    while ((nbLus = fread(buffer, sizeof(uint8_t), 1024, fichier)) > 0)
    {
        sha256_update(&ctx, buffer, nbLus);
    }

    if (ferror(fichier))
    {
        perror("Erreur lors de la lecture du fichier");
        fclose(fichier);
        return 0;
    }

    if (fclose(fichier) != 0)
    {
        perror("Erreur lors de la fermeture du fichier");
        return 0;
    }

    uint8_t digest[SHA256_BLOCK_SIZE];
    sha256_final(&ctx, digest);

    for (int i = 0; i < SHA256_BLOCK_SIZE; i++)
    {
        sprintf(&digestHex[2 * i], "%02x", (unsigned int)digest[i]);
    }

    return 1;
}