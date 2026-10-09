#include <stdio.h>

#include "../outils/rsa_common_header.h"
#include "phase1.h"

FILE *logfp;

void afficherCle(rsaKey_t key)
{
    printf("E = %lx\n",key.E);
    printf("N = %lx\n",key.N);
}

void sauverCles(char *nomFichier, rsaKey_t pubKey, rsaKey_t priKey)
{
    FILE *f = fopen(nomFichier, "w");
    
    if (f == NULL)
    {
        perror("erreur lors du fopen");
        exit(1);
    }

    fprintf(f,"%lx %lx\n%lx %lx",pubKey.E,pubKey.N,priKey.E,priKey.N);
    fclose(f);
}

void chargerCles(char * nomFichier, rsaKey_t *pubKey, rsaKey_t *priKey)
{
    FILE *f = fopen(nomFichier, "r");

    if (f == NULL)
    {
        perror("erreur lors du fopen");
        exit(1);
    }

    fscanf(f,"%lx %lx %lx %lx",&pubKey->E, &pubKey->N, &priKey->E, &priKey->N);

    fclose(f);
}

uint64_t chiffrerCaractere(uint8_t caractere, rsaKey_t pubKey)
{
    uint64_t caractereChiffrer;

    caractereChiffrer = puissance_mod_n(caractere,pubKey.E,pubKey.N);

    return caractereChiffrer;
}

uint8_t dechiffrerCaractere(uint64_t caractere, rsaKey_t priKey)
{
    uint64_t caractereDechiffrer;

    caractereDechiffrer = puissance_mod_n(caractere,priKey.E,priKey.N);

    return (uint8_t) caractereDechiffrer;
}

void chiffrerTableau(uint8_t *entree, uint64_t *sortie, int taille, rsaKey_t pubKey)
{
    for (int i = 0; i < taille; i++)
    {
        sortie[i] = chiffrerCaractere(entree[i], pubKey);
    }
}

void dechiffrerTableau(uint64_t *entree, uint8_t *sortie, int taille, rsaKey_t priKey)
{
    for (int i = 0; i < taille; i++)
    {
        sortie[i] = dechiffrerCaractere(entree[i],priKey);
    }  
}

void chiffrerFichier(char *fichierIn, char *fichierOut, rsaKey_t pubKey)
{
    FILE *in = fopen(fichierIn, "rb");
    FILE *out = fopen(fichierOut, "wb");

    if (in == NULL || out == NULL)
    {
        perror("erreur fopen");
        exit(1);
    }

    uint8_t caractere;
    uint64_t chiffre;

    while (fread(&caractere, sizeof(uint8_t), 1, in) == 1)
    {
        chiffre = chiffrerCaractere(caractere,pubKey);
        fwrite(&chiffre, sizeof(uint64_t), 1, out);
    }

    fclose(in);
    fclose(out);
}

void dechiffrerFichier(char *fichierIn, char *fichierOut, rsaKey_t priKey)
{
    FILE *in = fopen(fichierIn, "rb");
    FILE *out = fopen(fichierOut, "wb");

    if (in == NULL || out == NULL)
    {
        perror("erreur fopen");
        exit(1);
    }

    uint8_t caractere;
    uint64_t chiffre;

    while (fread(&chiffre, sizeof(uint64_t), 1, in) == 1)
    {
        caractere = dechiffrerCaractere(chiffre,priKey);
        fwrite(&caractere, sizeof(uint8_t), 1, out);
    }

    fclose(in);
    fclose(out);
}

void fichierVersBase64(char *fichierIn, char *fichierOut)
{
    FILE *in = fopen(fichierIn,"rb");
    FILE *out = fopen(fichierOut,"wb");

    if(in == NULL || out == NULL)
    {
        perror ("erreur lors du fopen");
        exit(1);
    }

    /* récupération de la taille du fichier */
    fseek(in, 0, SEEK_END);
    long taille = ftell(in);
    rewind(in);

    unsigned char *buffer = malloc(taille);

    if (buffer == NULL)
    {
        perror("erreur malloc");
        exit(1);
    }

    fread(buffer, 1, taille, in);

    size_t tailleBase64;
    char *encode = base64_encode(buffer,taille,&tailleBase64);

    if (encode == NULL)
    {
        perror("erreur base64_encode");
        free(buffer);
        fclose(in);
        fclose(out);
        exit(1);
    }

    fwrite(encode,1,tailleBase64,out);

    free(buffer);
    free(encode);

    fclose(in);
    fclose(out);
}

void base64VersFichier(char *fichierIn, char *fichierOut)
{
    FILE *in = fopen(fichierIn,"rb");
    FILE *out = fopen(fichierOut,"wb");

    if (in == NULL || out == NULL)
    {
        perror ("erreur lors du fopen");
        exit(1);
    }

    fseek(in,0,SEEK_END);
    long taille = ftell(in);
    rewind(in);

    char *buffer = malloc(taille);

    if (buffer == NULL)
    {
        perror("erreur malloc");
        exit(1);
    }

    fread(buffer,1,taille,in);

    size_t tailleDecode;
    unsigned char *decode = base64_decode(buffer,taille,&tailleDecode);

    if (decode == NULL)
    {
        perror("erreur base64_encode");
        free(buffer);
        fclose(in);
        fclose(out);
        exit(1);
    }

    fwrite(decode,1,tailleDecode,out);

    free(buffer);
    free(decode);

    fclose(in);
    fclose(out);
}



