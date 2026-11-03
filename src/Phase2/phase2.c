#include "phase2.h"


void test() {
    fprintf(stdout, "JE COMPILE \n");
}

void puissance_mod_n_gmp(mpz_t res, uint64_t a, uint64_t e, uint64_t n) {

    mpz_t base, mod;
    mpz_inits(base, mod);

    mpz_set_ui(base, a);
    mpz_set_ui(mod, n);

    mpz_powm_ui(res, base, e, mod);

    //Libération mémoire variables mpz allouées dans le fct
    mpz_clears(base, mod);
}

