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
    fscanf(f,"%lx %lx %lx %lx",&(keyPair->pubKey.E), &(keyPair->pubKey.N), &(keyPair->privKey.E), &(keyPair->privKey.N));
    closeFile(f);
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

    /* récupération de la taille du fichier */
    fseek(in, 0, SEEK_END);
    long taille = ftell(in);
    rewind(in);

    unsigned char *buffer = malloc(taille);

    if (buffer == NULL)
    {
        perror("erreur malloc");
        exit(3);
    }

    fread(buffer, 1, taille, in);

    size_t tailleBase64;
    char *encode = base64_encode(buffer,taille,&tailleBase64);

    if (encode == NULL)
    {
        perror("erreur base64_encode");
        free(buffer);
        closeFile(in);
        closeFile(out);
        exit(4);
    }

    fwrite(encode,1,tailleBase64,out);

    free(buffer);
    free(encode);

    closeFile(in);
    closeFile(out);
}

void base64VersFichier(const char *fichierIn, const char *fichierOut)
{
    FILE *in = openFile(fichierIn,"rb");
    FILE *out = openFile(fichierOut,"wb");

    fseek(in,0,SEEK_END);
    long taille = ftell(in);
    rewind(in);

    char *buffer = malloc(taille);

    if (buffer == NULL)
    {
        perror("erreur malloc");
        exit(3);
    }

    fread(buffer,1,taille,in);

    size_t tailleDecode;
    unsigned char *decode = base64_decode(buffer,taille,&tailleDecode);

    if (decode == NULL)
    {
        perror("erreur base64_decode");
        free(buffer);
        closeFile(in);
        closeFile(out);
        exit(4);
    }

    fwrite(decode,1,tailleDecode,out);

    free(buffer);
    free(decode);

    closeFile(in);
    closeFile(out);
}
