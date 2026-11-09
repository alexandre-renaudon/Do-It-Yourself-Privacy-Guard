#include "../src/outils/rsa_common_header.h"
#include "../src/Phase2/phase2.h"
#include "../src/outils/utils.h"

FILE* logfp ;

static void test_puissance_mod_n_gmp() {
    //Faire 10aine de tests avec des valeurs A E et N choisies aléatoirement/ ou reprendre test Phase 1 ?
}

static void test_chiffrement_dechiffrement_bloc(void)
{
    rsaKey_t pubKey;
    rsaKey_t privKey;

    genKeysRabin_GMP(&pubKey, &privKey, MAX_PRIME);

    uint32_t valeurs[] = {0, 1, 2, 42, (uint32_t)(pubKey.N / 2), (uint32_t)(pubKey.N - 1)};

    int nbTests = sizeof(valeurs) / sizeof(valeurs[0]);

    for (int i = 0; i < nbTests; i++)
    {
        block_t blocOriginal;
        block_t blocDechiffre = {0, 0, 0, 0};

        convertInt2uchar(valeurs[i], blocOriginal);

        uint64_t blocChiffre = chiffrerBloc(blocOriginal, pubKey);

        dechiffrerBloc(blocChiffre, blocDechiffre, privKey);

        if (memcmp(blocOriginal, blocDechiffre, BLOCK_SIZE) == 0)
        {
            printf("[OK] Bloc %d : valeur %u\n", i + 1, valeurs[i]);
        }
        else
        {
            printf("[ECHEC] Bloc %d : valeur %u\n", i + 1, valeurs[i]);
        }
    }
}

static void tester_fichier(const uint8_t *donnees, size_t taille, int numero)
{
    const char *fichierOriginal = "tests/test_original.bin";
    const char *fichierChiffre = "tests/test_chiffre.bin";
    const char *fichierDechiffre = "tests/test_dechiffre.bin";

    rsaKey_t pubKey;
    rsaKey_t privKey;

    genKeysRabin_GMP(&pubKey, &privKey, MAX_PRIME);

    FILE *f = openFile(fichierOriginal, "wb");

    fwrite(donnees, sizeof(uint8_t), taille, f);

    closeFile(f);

    chiffrageBlocFichier(fichierOriginal, fichierChiffre, pubKey);

    dechiffrage_bloc_fichier(fichierChiffre, fichierDechiffre, privKey);

    uint8_t *resultat = malloc(taille);

    if (resultat == NULL)
    {
        printf("[ECHEC] Cas fichier %d : erreur malloc\n", numero);
        return;
    }

    f = openFile(fichierDechiffre, "rb");

    size_t tailleLue = fread(resultat, sizeof(uint8_t), taille, f);

    closeFile(f);

    if (tailleLue == taille && memcmp(donnees, resultat, taille) == 0)
    {
        printf("[OK] Cas fichier %d : %zu octet(s)\n", numero, taille);
    }
    else
    {
        printf("[ECHEC] Cas fichier %d : %zu octet(s)\n", numero, taille);
    }

    free(resultat);

    remove(fichierOriginal);
    remove(fichierChiffre);
    remove(fichierDechiffre);
}


static void test_chiffrement_dechiffrement_fichier(void)
{
    uint8_t cas1[] = {7};

    uint8_t cas2[] = {1, 0, 0, 0};

    uint8_t cas3[] = {1, 0, 0, 0, 2};

    uint8_t cas4[] = {1, 0, 0, 0, 2, 0, 0, 0, 3};

    tester_fichier(cas1, sizeof(cas1), 1);
    tester_fichier(cas2, sizeof(cas2), 2);
    tester_fichier(cas3, sizeof(cas3), 3);
    tester_fichier(cas4, sizeof(cas4), 4);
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

    if (cleOriginale.E == cleChargee.E && cleOriginale.N == cleChargee.N)
    {
        printf("[OK] Sauvegarde/chargement cle publique Base64\n");
    }
    else
    {
        printf("[ECHEC] Sauvegarde/chargement cle publique Base64\n");

        printf("Originale : E=%lx N=%lx\n", cleOriginale.E, cleOriginale.N);

        printf("Chargee   : E=%lx N=%lx\n", cleChargee.E, cleChargee.N);
    }

    remove(fichierCle);
}


int main() {
    logfp =  openFile("./logs/logfp.log","w");

    printf("\n========================================\n");
    printf("DEBUT TESTS CHIFFREMENT/DECHIFFREMENT BLOC\n");
    printf("========================================\n");

    test_chiffrement_dechiffrement_bloc();

    printf("FIN TESTS CHIFFREMENT/DECHIFFREMENT BLOC\n");


    printf("\n========================================\n");
    printf("DEBUT TESTS CHIFFREMENT/DECHIFFREMENT FICHIER\n");
    printf("========================================\n");

    test_chiffrement_dechiffrement_fichier();

    printf("FIN TESTS CHIFFREMENT/DECHIFFREMENT FICHIER\n");


    printf("\n========================================\n");
    printf("DEBUT TEST CLE PUBLIQUE BASE64\n");
    printf("========================================\n");

    test_cle_publique_base64();

    printf("FIN TEST CLE PUBLIQUE BASE64\n");

    closeFile(logfp);
    return 0;
}
