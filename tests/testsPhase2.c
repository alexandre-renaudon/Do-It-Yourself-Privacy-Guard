#include "../src/outils/rsa_common_header.h"
#include "../src/Phase2/phase2.h"
#include "../src/outils/utils.h"

FILE* logfp ;

static void test_puissance_mod_n_gmp() {
    //Faire 10aine de tests avec des valeurs A E et N choisies aléatoirement/ ou reprendre test Phase 1 ?
}

int main() {
    logfp =  openFile("./logs/logfp.log","w");
    closeFile(logfp);
    return 0;
}
