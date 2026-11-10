#ifndef PHASE2_H_INCLUDED
#define PHASE2_H_INCLUDED

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <gmp.h>
#include "../Phase1/phase1.h"

//Prototypage des fonctions de int2char.c

uint32_t convert_4byte2int(uint8_t *b);
void convertInt2uchar(uint32_t nb,uint8_t *tab4bytes);

//Prototypage des fonctions utilisant GMP

void Bezout_GMP (uint64_t a,uint64_t b,mpz_t u,mpz_t v, mpz_t r);
void BezoutRSA_GMP(uint64_t a,uint64_t b,mpz_t u,mpz_t v);
void genKeysRabin_GMP(rsaKey_t *pubKey,rsaKey_t *privKey,uint64_t max_prime);

//Prototypage des fonctions de la phase 2

void puissance_mod_n_gmp(mpz_t res,uint64_t a, uint64_t e, uint64_t n);
uint64_t chiffrerBloc(uint8_t *bloc, rsaKey_t pubKey);
void dechiffrerBloc(uint64_t intChiffre, uint8_t *blocDechiffre, rsaKey_t privKey);
// Ces fonctions renvoient 1 en cas de succes et 0 en cas d'erreur d'entree/sortie.
int chiffrageBlocFichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t pubKey);
int dechiffrage_bloc_fichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t privKey);
int sauvegarder_cle_publique_base64(rsaKey_t pubKey, const char *fichierSortie);
int charger_cle_publique_base64(const char *fichierEntree, rsaKey_t *pubKey);
int conversion_binaire_chiffre_vers_base64(const char *fichierEntree, const char *fichierSortie);
int conversion_base64_vers_binaire_chiffre(const char *fichierBase64, const char *fichierSortie);


#endif // PHASE2_H_INCLUDED
