#include "phase2.h"

void test() {
    fprintf(stdout, "Taille uint64: %lu \n", sizeof(uint64_t    ));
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

uint64_t chiffrerBloc(uint8_t *bloc, rsaKey_t pubKey) {
    mpz_t blocChiffre;
    mpz_init(blocChiffre);

    uint32_t blocInt = convert_4byte2int(bloc);
    assert(N > blocInt); // Si inférieur ou égal => Perte de la valeur chiffrée
    puissance_mod_n_gmp(blocChiffre, blocInt, pubKey.E, pubKey.N);

    uint64_t intChiffre = mpz_get_ui(blocChiffre);
    //Ok tant que N <= uint64_t (Donc devrait commencer à déconner lorsque max_prime dépasse 2^32 lors de la génération de clés)

    mpz_clear(blocChiffre);

    return intChiffre;
}

void dechiffrerBloc(uint64_t intChiffre, uint8_t *blocDechiffre, rsaKey_t privKey) {
    mpz_t intDechiffre;
    mpz_init(intDechiffre);

    puissance_mod_n_gmp(intDechiffre, intChiffre, privKey.E, privKey.N);
    //Puisqu'on a entré un uint32 dans chiffreBloc, lors du déchiffrage on devrait également se retrouver avec uint32
    uint32_t blocInt = mpz_get_ui(intDechiffre);

    convertInt2uchar(blocInt, blocDechiffre);

    mpz_clear(intDechiffre);
}

