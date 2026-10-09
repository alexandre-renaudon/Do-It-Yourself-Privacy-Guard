#ifndef PHASE1_H
#define PHASE1_H

#include "../outils/rsa_common_header.h"

void afficherCle(rsaKey_t key);

void sauverCles(char *nomFichier, rsaKey_t pubKey, rsaKey_t priKey);
void chargerCles(char *nomFichier, rsaKey_t *pubKey, rsaKey_t *priKey);

uint64_t chiffrerCaractere(uint8_t caractere, rsaKey_t pubKey);
uint8_t dechiffrerCaractere(uint64_t caractere, rsaKey_t priKey);
 /**/
int64_t bezout(uint64_t a, uint64_t b, int64_t *u, int64_t *v);
int64_t bezoutRSA(uint64_t a, uint64_t b, int64_t *u, int64_t *v);

void genKeysRabin(rsaKey_t *pubKey, rsaKey_t *privKey, uint64_t max_prime);
uint64_t puissance_mod_n(uint64_t a, uint64_t e, uint64_t n);

void chiffrerTableau(uint8_t *entree, uint64_t *sortie, int taille, rsaKey_t pubKey);
void dechiffrerTableau(uint64_t *entree, uint8_t *sortie, int taille, rsaKey_t priKey);

void chiffrerFichier(char *fichierIn, char *fichierOut, rsaKey_t pubKey);
void dechiffrerFichier(char *fichierIn, char *fichierOut, rsaKey_t priKey);

char *base64_encode(const unsigned char *data, size_t input_length, size_t *output_length);
unsigned char *base64_decode(const char *data, size_t input_length, size_t *output_length);
void base64_cleanup(void);
void fichierVersBase64(char *fichierIn, char *fichierOut);
void base64VersFichier(char *fichierIn, char *fichierOut);

#endif