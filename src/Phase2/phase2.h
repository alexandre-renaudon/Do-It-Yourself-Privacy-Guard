#ifndef PHASE2_H_INCLUDED
#define PHASE2_H_INCLUDED

#include "../Phase1/phase1.h"
#include <gmp.h>

//Prototypage des fonctions de int2char.c

uint32_t convert_4byte2int(uint8_t *b);
void convertInt2uchar(uint32_t nb,uint8_t *tab4bytes);

//Prototypage des fonctions de la phase 2

void test();
void puissance_mod_n_gmp(mpz_t res,uint64_t a, uint64_t e, uint64_t n);

#endif // PHASE2_H_INCLUDED
