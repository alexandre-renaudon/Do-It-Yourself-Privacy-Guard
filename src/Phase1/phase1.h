#ifndef __PHASE_1_H__
#define __PHASE_1_H__

#include "../outils/rsa_common_header.h"

//Prototypage des fonctions de rsa_tools.c

uint64_t puissance_mod_n(uint64_t a, uint64_t e, uint64_t n);
void genKeysRabin(rsaKey_t *pubKey, rsaKey_t *privKey, uint64_t max_prime);

//Prototypage des fonctions de bezout.c

int64_t bezout(uint64_t a, uint64_t b, int64_t *u, int64_t *v);
int64_t bezoutRSA(uint64_t a, uint64_t b, int64_t *u, int64_t *v);

//Prototypage des fonctions de  other_base64.c

void base64_cleanup(void);
char *base64_encode(const unsigned char *data, size_t input_length, size_t *output_length);
unsigned char *base64_decode(const char *data, size_t input_length, size_t *output_length);

//Prototypage des fonctions de phase1.c

void afficherCle(const rsaKey_t *key);

void sauverCles(const char *nomFichier,const rsaKey_t *pubKey,const rsaKey_t *priKey);
void chargerCles(const char *nomFichier, rsaKey_t *pubKey, rsaKey_t *priKey);

uint64_t chiffrerCaractere(uint8_t caractere, const rsaKey_t *pubKey);
uint8_t dechiffrerCaractere(uint64_t caractere, const rsaKey_t *priKey);

void chiffrerTableau(const uint8_t *entree, uint64_t *sortie, int taille, const rsaKey_t *pubKey);
void dechiffrerTableau(const uint64_t *entree, uint8_t *sortie, int taille, const rsaKey_t *priKey);

void chiffrerFichier(const char *fichierIn, const char *fichierOut, const rsaKey_t *pubKey);
void dechiffrerFichier(const char *fichierIn, const char *fichierOut, const rsaKey_t *priKey);

void fichierVersBase64(const char *fichierIn, const char *fichierOut);
void base64VersFichier(const char *fichierIn, const char *fichierOut);

#endif
