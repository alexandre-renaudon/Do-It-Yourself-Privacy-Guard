#include "phase1.h"

/// 1. Affichage et persistance des cles

void afficherCle(rsaKey_t key)
{
    printf("E = %lx\n",key.E);
    printf("N = %lx\n",key.N);
}

void sauverCles(const char *nomFichier,const keyPair_t *keyPair)
{
    FILE *f = openFile(nomFichier, "w");
    fprintf(f,"%lx %lx\n%lx %lx",keyPair->pubKey.E,keyPair->pubKey.N,keyPair->privKey.E,keyPair->privKey.N);
    closeFile(f);
}

void chargerCles(const char *nomFichier, keyPair_t *keyPair)
{
    FILE *f = openFile(nomFichier, "r");

    keyPair_t clesChargees;
    if (fscanf(f, "%lx %lx %lx %lx",
               &clesChargees.pubKey.E, &clesChargees.pubKey.N,
               &clesChargees.privKey.E, &clesChargees.privKey.N) != 4)
    {
        fprintf(stderr, "Erreur : fichier de cles incomplet ou invalide : %s\n", nomFichier);
        closeFile(f);
        exit(1);
    }

    closeFile(f);
    *keyPair = clesChargees;
}

/// 2. Chiffrement RSA des caracteres et des tableaux

uint64_t chiffrerCaractere(uint8_t caractere, rsaKey_t pubKey)
{
    return puissance_mod_n(caractere,pubKey.E,pubKey.N);
}

uint8_t dechiffrerCaractere(uint64_t caractere, rsaKey_t priKey)
{
    uint64_t caractereDechiffrer;
    caractereDechiffrer = puissance_mod_n(caractere,priKey.E,priKey.N);
    return (uint8_t) caractereDechiffrer;
}

void chiffrerTableau(const uint8_t *entree, uint64_t *sortie, int taille, rsaKey_t pubKey)
{
    for (int i = 0; i < taille; i++)
    {
        sortie[i] = chiffrerCaractere(entree[i], pubKey);
    }
}

void dechiffrerTableau(const uint64_t *entree, uint8_t *sortie, int taille, rsaKey_t priKey)
{
    for (int i = 0; i < taille; i++)
    {
        sortie[i] = dechiffrerCaractere(entree[i],priKey);
    }
}

/// 3. Chiffrement et dechiffrement de fichiers

void chiffrerFichier(const char *fichierIn, const char *fichierOut, rsaKey_t pubKey)
{
    FILE *in = openFile(fichierIn, "rb");
    FILE *out = openFile(fichierOut, "wb");

    uint8_t caractere;
    uint64_t chiffre;

    while (fread(&caractere, sizeof(uint8_t), 1, in) == 1)
    {
        chiffre = chiffrerCaractere(caractere, pubKey);
        fwrite(&chiffre, sizeof(uint64_t), 1, out);
    }

    closeFile(in);
    closeFile(out);
}

void dechiffrerFichier(const char *fichierIn, const char *fichierOut, rsaKey_t priKey)
{
    FILE *in = openFile(fichierIn, "rb");
    FILE *out = openFile(fichierOut, "wb");

    uint8_t caractere;
    uint64_t chiffre;

    while (fread(&chiffre, sizeof(uint64_t), 1, in) == 1)
    {
        caractere = dechiffrerCaractere(chiffre,priKey);
        fwrite(&caractere, sizeof(uint8_t), 1, out);
    }

    closeFile(in);
    closeFile(out);
}

/// 4. Conversion entre octets, fichiers et Base64

char* arrBytesToArrBase64(const uint8_t *arrBytes, size_t input_length,size_t *output_length)
{
    return base64_encode(arrBytes, input_length, output_length);
}

unsigned char* arrBase64ToArrBytes(const char *arrBase64, size_t input_length,size_t *output_length)
{
    return base64_decode(arrBase64, input_length, output_length);
}

void fichierVersBase64(const char *fichierIn, const char *fichierOut)
{
    FILE *in = openFile(fichierIn,"rb");
    FILE *out = openFile(fichierOut,"wb");

    if (fseek(in, 0, SEEK_END) != 0)
    {
        perror(fichierIn);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    long taille = ftell(in);
    if (taille < 0 || (uintmax_t)taille > SIZE_MAX ||
        fseek(in, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "Erreur : taille ou lecture du fichier invalide : %s\n", fichierIn);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    unsigned char *buffer = malloc(taille > 0 ? (size_t)taille : 1);

    if (buffer == NULL)
    {
        perror("erreur malloc");
        exit(3);
    }

    if (fread(buffer, 1, (size_t)taille, in) != (size_t)taille || ferror(in))
    {
        fprintf(stderr, "Erreur lors de la lecture du fichier : %s\n", fichierIn);
        free(buffer);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    size_t tailleBase64;
    char *encode = base64_encode(buffer, (size_t)taille, &tailleBase64);

    if (encode == NULL)
    {
        fprintf(stderr, "Erreur lors de l'encodage Base64 du fichier : %s\n", fichierIn);
        free(buffer);
        closeFile(in);
        closeFile(out);
        exit(4);
    }

    if (fwrite(encode, 1, tailleBase64, out) != tailleBase64)
    {
        fprintf(stderr, "Erreur lors de l'ecriture du fichier Base64 : %s\n", fichierOut);
        free(buffer);
        free(encode);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    free(buffer);
    free(encode);

    closeFile(in);
    closeFile(out);
}

void base64VersFichier(const char *fichierIn, const char *fichierOut)
{
    FILE *in = openFile(fichierIn,"rb");
    FILE *out = openFile(fichierOut,"wb");

    if (fseek(in, 0, SEEK_END) != 0)
    {
        perror(fichierIn);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    long taille = ftell(in);
    if (taille < 0 || (uintmax_t)taille > SIZE_MAX ||
        fseek(in, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "Erreur : taille ou lecture du fichier invalide : %s\n", fichierIn);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    char *buffer = malloc(taille > 0 ? (size_t)taille : 1);

    if (buffer == NULL)
    {
        perror("erreur malloc");
        exit(3);
    }

    if (fread(buffer, 1, (size_t)taille, in) != (size_t)taille || ferror(in))
    {
        fprintf(stderr, "Erreur lors de la lecture du fichier Base64 : %s\n", fichierIn);
        free(buffer);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    if (taille == 0)
    {
        free(buffer);
        closeFile(in);
        closeFile(out);
        return;
    }

    size_t tailleDecode;
    unsigned char *decode = base64_decode(buffer, (size_t)taille, &tailleDecode);

    if (decode == NULL)
    {
        fprintf(stderr, "Erreur lors du decodage Base64 du fichier : %s\n", fichierIn);
        free(buffer);
        closeFile(in);
        closeFile(out);
        exit(4);
    }

    if (fwrite(decode, 1, tailleDecode, out) != tailleDecode)
    {
        fprintf(stderr, "Erreur lors de l'ecriture du fichier decode : %s\n", fichierOut);
        free(buffer);
        free(decode);
        closeFile(in);
        closeFile(out);
        exit(3);
    }

    free(buffer);
    free(decode);

    closeFile(in);
    closeFile(out);
}
