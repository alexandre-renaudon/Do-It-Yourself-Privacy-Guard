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

int signerFichierSHA(const char *fileIn, const char *fileOut, rsaKey_t clePrivee)
{
    if (fileIn == NULL || fileOut == NULL || clePrivee.E == 0 || clePrivee.N == 0)
    {
        fprintf(stderr, "Erreur : fichier ou cle privee invalide.\n");
        return 0;
    }

    char digestHex[SHA256_BLOCK_SIZE * 2 + 1];

    if (!calculerSHA(fileIn, digestHex))
        return 0;

    FILE *sortie = fopen(fileOut, "wb");

    if (sortie == NULL)
    {
        perror(fileOut);
        return 0;
    }

    /* Meme format que la phase 2 : longueur, puis blocs RSA. */
    uint64_t tailleDigest = SHA256_BLOCK_SIZE * 2;
    int succes = fwrite(&tailleDigest, sizeof(tailleDigest), 1, sortie) == 1;

    for (size_t i = 0; succes && i < tailleDigest; i += BLOCK_SIZE)
    {
        uint8_t bloc[BLOCK_SIZE];
        memcpy(bloc, &digestHex[i], BLOCK_SIZE);

        if (convert_4byte2int(bloc) >= clePrivee.N)
        {
            fprintf(stderr, "Erreur : Module RSA trop petit pour ce bloc.\n");
            succes = 0;
            break;
        }

        uint64_t blocSigne = chiffrerBloc(bloc, clePrivee);

        succes = fwrite(&blocSigne, sizeof(blocSigne), 1, sortie) == 1;
    }

    if (fclose(sortie) != 0)
        succes = 0;

    if (!succes)
        fprintf(stderr, "Erreur lors de l'ecriture du digest signe.\n");

    return succes;
}

int verifierSignatureSHA(const char *fileIn, const char *fichierSignatureBin, rsaKey_t clePublique)
{
    if (fileIn == NULL || fichierSignatureBin == NULL || clePublique.E == 0 || clePublique.N == 0)
    {
        fprintf(stderr, "Erreur : fichier ou cle publique invalide.\n");
        return 0;
    }

    char digestHex[SHA256_BLOCK_SIZE * 2 + 1];

    if (!calculerSHA(fileIn, digestHex))
        return 0;

    FILE *signature = fopen(fichierSignatureBin, "rb");

    if (signature == NULL)
    {
        perror(fichierSignatureBin);
        return 0;
    }

    uint64_t tailleDigest;

    if (fread(&tailleDigest, sizeof(tailleDigest), 1, signature) != 1 ||
        tailleDigest != SHA256_BLOCK_SIZE * 2)
    {
        fclose(signature);
        return 0;
    }

    int valide = 1;
    mpz_t blocRecupere;
    mpz_init(blocRecupere);

    for (size_t i = 0; valide && i < tailleDigest; i += BLOCK_SIZE)
    {
        uint64_t blocSigne;

        if (fread(&blocSigne, sizeof(blocSigne), 1, signature) != 1 || blocSigne >= clePublique.N)
        {
            valide = 0;
            break;
        }

        puissance_mod_n_gmp(blocRecupere, blocSigne, clePublique.E, clePublique.N);

        uint8_t blocAttendu[BLOCK_SIZE];
        memcpy(blocAttendu, &digestHex[i], BLOCK_SIZE);

        uint32_t valeurAttendue = convert_4byte2int(blocAttendu);

        if (mpz_cmp_ui(blocRecupere, valeurAttendue) != 0)
            valide = 0;
    }

    mpz_clear(blocRecupere);

    if (fgetc(signature) != EOF || ferror(signature))
        valide = 0;

    if (fclose(signature) != 0)
        valide = 0;

    return valide;
}