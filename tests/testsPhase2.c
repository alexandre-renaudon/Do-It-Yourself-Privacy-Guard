#include "../src/outils/rsa_common_header.h"
#include "../src/Phase2/phase2.h"
#include "../src/outils/utils.h"

FILE* logfp ;

static void test_puissance_mod_n_gmp() {
    //Faire 10aine de tests avec des valeurs A E et N choisies aléatoirement/ ou reprendre test Phase 1 ?
}


static void test_cle_publique_base64(void)
{
    const char *fichierCle = "tests/test_cle_publique.b64";

    rsaKey_t cleOriginale;
    cleOriginale.E = 17;
    cleOriginale.N = 3233;

    rsaKey_t cleChargee;
    cleChargee.E = 0;
    cleChargee.N = 0;

    sauvegarder_cle_publique_base64(cleOriginale, fichierCle);
    charger_cle_publique_base64(fichierCle, &cleChargee);

    if (cleOriginale.E == cleChargee.E &&
        cleOriginale.N == cleChargee.N)
    {
        printf("[OK] Sauvegarde/chargement cle publique Base64\n");
    }
    else
    {
        printf("[ECHEC] Sauvegarde/chargement cle publique Base64\n");

        printf("Originale : E=%lx N=%lx\n",
               cleOriginale.E,
               cleOriginale.N);

        printf("Chargee   : E=%lx N=%lx\n",
               cleChargee.E,
               cleChargee.N);
    }

    remove(fichierCle);
}

int main() {
    logfp =  openFile("./logs/logfp.log","w");

    
    test_cle_publique_base64();

    closeFile(logfp);
    return 0;
}
