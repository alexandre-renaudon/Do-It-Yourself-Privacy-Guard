#include "phase4.h"

/// 1. Calcul du digest SHA-256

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

/// 2. Signature et verification du digest d'un fichier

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

/// 3. Chiffrement et signature du digest, puis verification

int signerDigestChiffreSHA(const char *fileIn, const char *fichierDigestChiffre, const char *fichierSignatureBin, rsaKey_t clePubliqueChiffrement, rsaKey_t clePriveeSignature)
{
    if (fileIn == NULL || fichierDigestChiffre == NULL || fichierSignatureBin == NULL)
    {
        fprintf(stderr, "Erreur : nom de fichier invalide.\n");
        return 0;
    }

    if (strcmp(fileIn, fichierDigestChiffre) == 0 || strcmp(fileIn, fichierSignatureBin) == 0 || strcmp(fichierDigestChiffre, fichierSignatureBin) == 0)
    {
        fprintf(stderr, "Erreur : les fichiers doivent etre distincts.\n");
        return 0;
    }

    if (clePubliqueChiffrement.E == 0 || clePubliqueChiffrement.N == 0 || clePriveeSignature.E == 0 || clePriveeSignature.N <= UINT32_MAX)
    {
        fprintf(stderr, "Erreur : cle invalide ou module RSA insuffisant.\n");
        return 0;
    }

    /* Calculer le digest puis le chiffrer avec la cle publique. */
    if (!signerFichierSHA(fileIn, fichierDigestChiffre, clePubliqueChiffrement))
    {
        return 0;
    }

    /* Signer les octets du digest chiffre avec la cle privee. */
    return chiffrageBlocFichier(fichierDigestChiffre, fichierSignatureBin, clePriveeSignature);
}

int verifierDigestChiffreSHA(const char *fileIn, const char *fichierSignatureBin, rsaKey_t clePubliqueSignature, rsaKey_t clePriveeChiffrement)
{
    if (fileIn == NULL || fichierSignatureBin == NULL || clePubliqueSignature.E == 0 || clePubliqueSignature.N == 0 || clePriveeChiffrement.E == 0 || clePriveeChiffrement.N == 0)
    {
        fprintf(stderr, "Erreur : fichier ou cle invalide.\n");
        return 0;
    }

    char digestHex[SHA256_BLOCK_SIZE * 2 + 1];

    if (!calculerSHA(fileIn, digestHex))
        return 0;

    uint8_t digestChiffre[sizeof(uint64_t) * (1 + SHA256_BLOCK_SIZE * 2 / BLOCK_SIZE)];

    const size_t tailleDigestChiffre = sizeof(digestChiffre);
    const size_t tailleDigest = SHA256_BLOCK_SIZE * 2;

    FILE *signature = fopen(fichierSignatureBin, "rb");

    if (signature == NULL)
    {
        perror(fichierSignatureBin);
        return 0;
    }

    uint64_t tailleSignee;

    if (fread(&tailleSignee, sizeof(tailleSignee), 1, signature) != 1 || tailleSignee != tailleDigestChiffre)
    {
        fclose(signature);
        return 0;
    }

    int valide = 1;

    mpz_t blocRecupere;
    mpz_init(blocRecupere);

    /* Retrouver le digest chiffre avec la cle publique de signature. */
    for (size_t i = 0; valide && i < tailleDigestChiffre; i += BLOCK_SIZE)
    {
        uint64_t blocSigne;

        if (fread(&blocSigne, sizeof(blocSigne), 1, signature) != 1 || blocSigne >= clePubliqueSignature.N)
        {
            valide = 0;
            break;
        }

        puissance_mod_n_gmp(blocRecupere, blocSigne, clePubliqueSignature.E, clePubliqueSignature.N);

        if (mpz_cmp_ui(blocRecupere, UINT32_MAX) > 0)
        {
            valide = 0;
            break;
        }

        convertInt2uchar((uint32_t)mpz_get_ui(blocRecupere), &digestChiffre[i]);
    }

    if (fgetc(signature) != EOF || ferror(signature))
        valide = 0;

    if (fclose(signature) != 0)
        valide = 0;

    /* Verifier la longueur du digest retrouve. */
    if (valide)
    {
        uint64_t tailleRetrouvee;

        memcpy(&tailleRetrouvee, digestChiffre, sizeof(tailleRetrouvee));

        if (tailleRetrouvee != tailleDigest)
            valide = 0;
    }

    /* Dechiffrer le digest et le comparer au digest recalcule. */
    for (size_t i = 0; valide && i < tailleDigest; i += BLOCK_SIZE)
    {
        size_t position = sizeof(uint64_t) * (1 + i / BLOCK_SIZE);

        uint64_t blocChiffre;

        memcpy(&blocChiffre, &digestChiffre[position], sizeof(blocChiffre));

        if (blocChiffre >= clePriveeChiffrement.N)
        {
            valide = 0;
            break;
        }

        puissance_mod_n_gmp(blocRecupere, blocChiffre, clePriveeChiffrement.E, clePriveeChiffrement.N);

        uint8_t blocAttendu[BLOCK_SIZE];

        memcpy(blocAttendu, &digestHex[i], BLOCK_SIZE);

        uint32_t valeurAttendue = convert_4byte2int(blocAttendu);

        if (mpz_cmp_ui(blocRecupere, valeurAttendue) != 0)
            valide = 0;
    }

    mpz_clear(blocRecupere);

    return valide;
}