#include "../src/outils/rsa_common_header.h"
#include "../src/Phase2/phase2.h"
#include "../src/outils/utils.h"

FILE* logfp ;
static int nbEchecsTests;
static int nbTestsTotal;

static void test_puissance_mod_n_gmp() 
{
    mpz_t resultat;
    mpz_init(resultat);

    for (int i=0; i<10; i++)
    {
        nbTestsTotal++;
        uint64_t a = rand() % 100 + 1;
        uint64_t e = rand() % 10 + 1;
        uint64_t n = rand() % 100 + 2;

        uint64_t attendu = puissance_mod_n(a, e, n);

        puissance_mod_n_gmp(resultat, a, e, n);

        if (mpz_cmp_ui(resultat, attendu) == 0)
        {
            printf("[OK] Test %d : %lu^%lu mod %lu = %lu\n",i + 1, a, e, n, attendu);
        }
        else
        {
            printf("[ECHEC] Test %d : %lu^%lu mod %lu\n",i + 1, a, e, n);

            printf("Attendu : %lu\n", attendu);
            gmp_printf("Obtenu : %Zd\n", resultat);
            nbEchecsTests++;
        }
    }

    mpz_clear(resultat);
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
        nbTestsTotal++;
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
            nbEchecsTests++;
        }
    }
}

static void tester_fichier(const uint8_t *donnees, size_t taille, int numero)
{
    nbTestsTotal++;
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

    if (!dechiffrage_bloc_fichier(fichierChiffre, fichierDechiffre, privKey))
    {
        printf("[ECHEC] Cas fichier %d : dechiffrement signale une erreur\n", numero);
        nbEchecsTests++;
        remove(fichierOriginal);
        remove(fichierChiffre);
        remove(fichierDechiffre);
        return;
    }

    uint8_t *resultat = malloc(taille);

    if (resultat == NULL)
    {
        printf("[ECHEC] Cas fichier %d : erreur malloc\n", numero);
        nbEchecsTests++;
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
        nbEchecsTests++;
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
    nbTestsTotal++;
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
        nbEchecsTests++;

        printf("Originale : E=%lx N=%lx\n", cleOriginale.E, cleOriginale.N);

        printf("Chargee   : E=%lx N=%lx\n", cleChargee.E, cleChargee.N);
    }

    remove(fichierCle);
}

static void tester_conversion_base64(
    const uint8_t *donnees,
    size_t tailleDonnees,
    const char *base64Attendu,
    size_t tailleBase64,
    int numero)
{
    const char *fichierOriginal = "tests/test_base64_original.bin";
    const char *fichierBase64 = "tests/test_base64.txt";
    const char *fichierFinal = "tests/test_base64_final.bin";

    FILE *f = openFile(fichierOriginal, "wb");

    fwrite(donnees, sizeof(uint8_t), tailleDonnees, f);

    closeFile(f);

    /* Test binaire -> Base64 */

    nbTestsTotal++;
    conversion_binaire_chiffre_vers_base64(
        fichierOriginal,
        fichierBase64
    );

    f = openFile(fichierBase64, "rb");

    char *resultatBase64 = malloc(tailleBase64);

    if (resultatBase64 == NULL)
    {
        printf("[ECHEC] Cas %d : erreur malloc\n", numero);
        nbEchecsTests++;
        closeFile(f);
        return;
    }

    size_t tailleLue = fread(
        resultatBase64,
        sizeof(char),
        tailleBase64,
        f
    );

    closeFile(f);

    if (tailleLue == tailleBase64 &&
        memcmp(resultatBase64, base64Attendu, tailleBase64) == 0)
    {
        printf("[OK] Cas %d : Binaire -> Base64\n", numero);
    }
    else
    {
        printf("[ECHEC] Cas %d : Binaire -> Base64\n", numero);
        nbEchecsTests++;
    }

    free(resultatBase64);

    /* Test Base64 -> binaire */

    nbTestsTotal++;
    if (!conversion_base64_vers_binaire_chiffre(fichierBase64, fichierFinal))
    {
        printf("[ECHEC] Cas %d : Base64 -> Binaire signale une erreur\n", numero);
        nbEchecsTests++;
        remove(fichierOriginal);
        remove(fichierBase64);
        remove(fichierFinal);
        return;
    }

    f = openFile(fichierFinal, "rb");

    uint8_t *donneesFinales = malloc(tailleDonnees);

    if (donneesFinales == NULL)
    {
        printf("[ECHEC] Cas %d : erreur malloc\n", numero);
        nbEchecsTests++;
        closeFile(f);
        return;
    }

    tailleLue = fread(
        donneesFinales,
        sizeof(uint8_t),
        tailleDonnees,
        f
    );

    closeFile(f);

    if (tailleLue == tailleDonnees &&
        memcmp(donneesFinales, donnees, tailleDonnees) == 0)
    {
        printf("[OK] Cas %d : Base64 -> Binaire\n", numero);
    }
    else
    {
        printf("[ECHEC] Cas %d : Base64 -> Binaire\n", numero);
        nbEchecsTests++;
    }

    free(donneesFinales);

    remove(fichierOriginal);
    remove(fichierBase64);
    remove(fichierFinal);
}


static void test_conversion_base64(void)
{
    uint8_t cas1[] = {'A'};

    uint8_t cas2[] = {'A', 'B'};

    uint8_t cas3[] = {'A', 'B', 'C'};

    uint8_t cas4[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G'};

    uint8_t cas5[] = {0x00, 0xFF, 0x10, 0x80};

    tester_conversion_base64(cas1, sizeof(cas1), "QQ==", 4, 1);
    tester_conversion_base64(cas2, sizeof(cas2), "QUI=", 4, 2);
    tester_conversion_base64(cas3, sizeof(cas3), "QUJD", 4, 3);
    tester_conversion_base64(cas4, sizeof(cas4), "QUJDREVGRw==", 12, 4);
    tester_conversion_base64(cas5, sizeof(cas5), "AP8QgA==", 8, 5);
}

static int test_entrees_invalides(void)
{
    int nbEchecs = 0;
    const char *fichierBase64 = "tests/test_base64_invalide.txt";
    const char *fichierBinaire = "tests/test_base64_invalide.bin";
    const char *fichierChiffre = "tests/test_chiffre_incomplet.bin";
    const char *fichierDechiffre = "tests/test_dechiffre_incomplet.bin";

    FILE *f = fopen(fichierBase64, "wb");
    if (f == NULL)
    {
        perror(fichierBase64);
        nbTestsTotal++;
        return 1;
    }
    fputs("AA=A", f);
    fclose(f);

    f = fopen(fichierBinaire, "wb");
    if (f == NULL)
    {
        perror(fichierBinaire);
        remove(fichierBase64);
        nbTestsTotal++;
        return 1;
    }
    fputs("keep", f);
    fclose(f);

    nbTestsTotal++;
    if (!conversion_base64_vers_binaire_chiffre(fichierBase64, fichierBinaire))
    {
        printf("[OK] Base64 mal forme refuse sans ecraser le fichier de sortie\n");
    }
    else
    {
        printf("[ECHEC] Base64 mal forme accepte\n");
        nbEchecs++;
    }

    f = fopen(fichierBinaire, "rb");
    char contenu[5] = {0};
    size_t taille = f != NULL ? fread(contenu, 1, sizeof(contenu) - 1, f) : 0;
    if (f != NULL) fclose(f);
    nbTestsTotal++;
    if (taille == 4 && memcmp(contenu, "keep", 4) == 0)
    {
        printf("[OK] La sortie reste intacte quand le Base64 est invalide\n");
    }
    else
    {
        printf("[ECHEC] La sortie est modifiee malgre un Base64 invalide\n");
        nbEchecs++;
    }

    f = fopen(fichierChiffre, "wb");
    if (f == NULL)
    {
        perror(fichierChiffre);
        remove(fichierBase64);
        remove(fichierBinaire);
        nbTestsTotal++;
        return nbEchecs + 1;
    }
    uint64_t tailleOriginale = 4;
    fwrite(&tailleOriginale, sizeof(tailleOriginale), 1, f);
    fclose(f);

    remove(fichierDechiffre);
    rsaKey_t cleInutilisee = {1, 17};
    nbTestsTotal++;
    if (!dechiffrage_bloc_fichier(fichierChiffre, fichierDechiffre, cleInutilisee))
    {
        printf("[OK] Fichier chiffre tronque refuse\n");
    }
    else
    {
        printf("[ECHEC] Fichier chiffre tronque accepte\n");
        nbEchecs++;
    }

    f = fopen(fichierDechiffre, "rb");
    nbTestsTotal++;
    if (f == NULL)
    {
        printf("[OK] Aucun fichier de sortie partiel cree en cas d'erreur\n");
    }
    else
    {
        printf("[ECHEC] Un fichier de sortie partiel a ete cree\n");
        fclose(f);
        remove(fichierDechiffre);
        nbEchecs++;
    }

    remove(fichierBase64);
    remove(fichierBinaire);
    remove(fichierChiffre);
    return nbEchecs;
}

int main() {
    int nbEchecs = 0;
    srand(time(NULL));

    logfp =  openFile("./logs/logfp.log","w");

    printf("\n========================================\n");
    printf("DEBUT TESTS PUISSANCE MOD N GMP\n");
    printf("========================================\n");

    test_puissance_mod_n_gmp();

    printf("FIN TESTS PUISSANCE MOD N GMP\n");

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

    printf("\n========================================\n");
    printf("DEBUT TEST CONVERSION BASE 64\n");
    printf("========================================\n");

    test_conversion_base64();

    printf("FIN TEST CONVERSION BASE 64\n");

    printf("\n========================================\n");
    printf("DEBUT TEST ENTREES INVALIDES PHASE 2\n");
    printf("========================================\n");

    nbEchecs += test_entrees_invalides();

    closeFile(logfp);
    nbEchecs += nbEchecsTests;
    int codeSortie = nbEchecs == 0 ? 0 : 1;
    printf("\nBILAN_PHASE phase=2 status=%s passed=%d failed=%d total=%d exit_code=%d\n",
           codeSortie == 0 ? "OK" : "ECHEC",
           nbTestsTotal - nbEchecs, nbEchecs, nbTestsTotal, codeSortie);
    return codeSortie;
}
