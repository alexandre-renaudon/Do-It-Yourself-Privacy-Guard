#ifndef __PHASE_1_H__
#define __PHASE_1_H__

#include "../outils/rsa_common_header.h"

/// \brief prototypage des fonctions de bezout.c

int64_t bezout(uint64_t a,uint64_t b,int64_t *u,int64_t *v);
int64_t bezoutRSA(uint64_t a,uint64_t b,int64_t *u,int64_t *v);

/// \brief prototypage des fonctions de rsa_tools.c

void erreur(char* msg);
uint64_t random_uint(uint64_t min,uint64_t max);
int premier (uint64_t n);
int decompose (uint64_t facteur[], uint64_t n);
uint64_t puissance(uint64_t a, uint64_t e);
uint64_t puissance_mod_n (uint64_t a, uint64_t e, uint64_t n);
uint64_t genereUint(uint64_t max,int *cpt);
int rabin (uint64_t a, uint64_t n);
int64_t genereUintRabin(uint64_t max,int *cpt);
uint64_t pgcdFast(uint64_t a,uint64_t b);
void genKeysRabin(rsaKey_t *pubKey,rsaKey_t *privKey,uint64_t max_prime);
void inputKey(uint64_t E,uint64_t N,rsaKey_t *key);
void verifRabin(uint64_t max,int iterations);

/// \brief prototypage des fonctions de phase1.c

#endif // __PHASE_1_H__
