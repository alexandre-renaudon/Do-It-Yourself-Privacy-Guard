#include "../src/Phase4/phase4.h"

FILE *logfp = NULL;

static int nbTests = 0;
static int nbOK = 0;

static int ecrireFichierTest(const char *nomFichier, const void *contenu, size_t taille)
{
    FILE *fichier = fopen(nomFichier, "wb");

    if (fichier == NULL)
    {
        perror(nomFichier);
        return 0;
    }

    int succes = fwrite(contenu, 1, taille, fichier) == taille;

    if (fclose(fichier) != 0)
        succes = 0;

    return succes;
}

static void verifier(const char *nomTest, int condition)
{
    nbTests++;

    if (condition)
        nbOK++;

    printf("%s %s\n", condition ? "[OK]" : "[ECHEC]", nomTest);
}

/* Creer un fichier, calculer son empreinte et verifier le resultat. */
static void testerDigest(const char *nomTest, const char *nomFichier, const void *contenu, size_t taille, const char *attendu)
{
    FILE *fichier = fopen(nomFichier, "wb");

    if (fichier == NULL)
    {
        perror("Creation du fichier de test");
        verifier(nomTest, 0);
        return;
    }

    int ecritureOK = fwrite(contenu, 1, taille, fichier) == taille;

    if (fclose(fichier) != 0)
        ecritureOK = 0;

    if (!ecritureOK)
    {
        fprintf(stderr, "Impossible de preparer %s\n", nomFichier);
        verifier(nomTest, 0);
        return;
    }

    char digestHex[SHA256_BLOCK_SIZE * 2 + 1];
    int calculOK = calculerSHA(nomFichier, digestHex);

    verifier(nomTest, calculOK && strcmp(digestHex, attendu) == 0);
}

static void testCalculerSHA(void)
{
    int testsAvant = nbTests;
    int okAvant = nbOK;

    puts("\n===== DEBUT DES TESTS : calculerSHA =====");

    testerDigest("Texte abc", "fichiers/test_sha_abc.txt", "abc", 3, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    testerDigest("Fichier vide", "fichiers/test_sha_vide.txt", "", 0, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    uint8_t binaire[] = {0, 1, 127, 128, 255};

    testerDigest("Fichier binaire", "fichiers/test_sha_binaire.bin", binaire, sizeof(binaire), "0150a92bb1212cd00516b65fde0704614760000963874fcbb11eaa734ee87809");

    uint8_t contenuLong[2500];

    for (size_t i = 0; i < sizeof(contenuLong); i++)
        contenuLong[i] = (uint8_t)(i % 256);

    testerDigest("Fichier de plus de 1024 octets", "fichiers/test_sha_long.bin", contenuLong, sizeof(contenuLong), "ed40853ee78d1ad8c3df77e385ac07c7e258ce34fdbb8c9b5b05a6326e79ec29");

    /* Ce fichier doit rester absent. Le message d'erreur est attendu. */
    char digestHex[SHA256_BLOCK_SIZE * 2 + 1];

    verifier("Fichier absent refuse", calculerSHA("fichiers/phase4_test_fichier_inexistant.txt", digestHex) == 0);

    printf("===== FIN DES TESTS : calculerSHA (%d/%d OK) =====\n", nbOK - okAvant, nbTests - testsAvant);
}

static void testSignaturesSHA(void)
{
    int testsAvant = nbTests;
    int okAvant = nbOK;

    puts("\n===== DEBUT DES TESTS : signatures SHA-256 =====");

    /* Paire de clefs fixe pour rendre les tests reproductibles. */
    rsaKey_t clePublique = {
        .E = 65537ULL,
        .N = 1000036000099ULL
    };

    rsaKey_t clePrivee = {
        .E = 983264276609ULL,
        .N = 1000036000099ULL
    };

    rsaKey_t mauvaiseCle = {
        .E = 65537ULL,
        .N = 1000076001443ULL
    };

    const char *nomMessage = "fichiers/test_signature_sha_message.txt";
    const char *nomSignature = "fichiers/test_signature_sha.bin";
    const char *original = "Message original";
    const char *modifie = "Message modifie";

    int preparationOK = ecrireFichierTest(nomMessage, original, strlen(original));

    if (!preparationOK)
    {
        verifier("Preparation du message de test", 0);
    }
    else
    {
        int signatureOK = signerFichierSHA(nomMessage, nomSignature, clePrivee) == 1;

        verifier("Creation de la signature", signatureOK);

        if (signatureOK)
        {
            verifier("Signature valide acceptee", verifierSignatureSHA(nomMessage, nomSignature, clePublique) == 1);

            verifier("Mauvaise cle publique refusee", verifierSignatureSHA(nomMessage, nomSignature, mauvaiseCle) == 0);

            int modificationOK = ecrireFichierTest(nomMessage, modifie, strlen(modifie));

            verifier("Fichier modifie refuse", modificationOK && verifierSignatureSHA(nomMessage, nomSignature, clePublique) == 0);

            /* Remettre le message original puis vider la signature. */
            int restaurationOK = ecrireFichierTest(nomMessage, original, strlen(original));

            int troncatureOK = ecrireFichierTest(nomSignature, "", 0);

            verifier("Signature tronquee refusee", restaurationOK && troncatureOK && verifierSignatureSHA(nomMessage, nomSignature, clePublique) == 0);
        }
    }

    printf("===== FIN DES TESTS : signatures SHA-256 (%d/%d OK) =====\n", nbOK - okAvant, nbTests - testsAvant);
}

static void testDigestChiffreSHA(void)
{
    int testsAvant = nbTests;
    int okAvant = nbOK;

    puts("\n===== DEBUT DES TESTS : digest chiffre et signe =====");

    rsaKey_t clePubliqueChiffrement = {
        .E = 65537ULL,
        .N = 1000036000099ULL
    };

    rsaKey_t clePriveeChiffrement = {
        .E = 983264276609ULL,
        .N = 1000036000099ULL
    };

    rsaKey_t clePubliqueSignature = {
        .E = 65537ULL,
        .N = 1000076001443ULL
    };

    rsaKey_t clePriveeSignature = {
        .E = 135887498393ULL,
        .N = 1000076001443ULL
    };

    const char *nomMessage = "fichiers/test_digest_chiffre_message.txt";
    const char *nomDigestChiffre = "fichiers/test_digest_chiffre.bin";
    const char *nomSignature = "fichiers/test_digest_chiffre_signature.bin";

    const char *original = "Message original";
    const char *modifie = "Message modifie";

    int preparationOK = ecrireFichierTest(nomMessage, original, strlen(original));

    if (!preparationOK)
    {
        verifier("Preparation du message de test", 0);
    }
    else
    {
        int signatureOK = signerDigestChiffreSHA(nomMessage, nomDigestChiffre, nomSignature, clePubliqueChiffrement, clePriveeSignature) == 1;

        verifier("Creation du digest chiffre et signe", signatureOK);

        if (signatureOK)
        {
            verifier("Digest chiffre et signe valide accepte", verifierDigestChiffreSHA(nomMessage, nomSignature, clePubliqueSignature, clePriveeChiffrement) == 1);

            verifier("Mauvaise cle publique de signature refusee", verifierDigestChiffreSHA(nomMessage, nomSignature, clePubliqueChiffrement, clePriveeChiffrement) == 0);

            verifier("Mauvaise cle privee de chiffrement refusee", verifierDigestChiffreSHA(nomMessage, nomSignature, clePubliqueSignature, clePriveeSignature) == 0);

            int modificationOK = ecrireFichierTest(nomMessage, modifie, strlen(modifie));

            verifier("Message modifie refuse", modificationOK && verifierDigestChiffreSHA(nomMessage, nomSignature, clePubliqueSignature, clePriveeChiffrement) == 0);

            int restaurationOK = ecrireFichierTest(nomMessage, original, strlen(original));

            int troncatureOK = ecrireFichierTest(nomSignature, "", 0);

            verifier("Signature tronquee refusee", restaurationOK && troncatureOK && verifierDigestChiffreSHA(nomMessage, nomSignature, clePubliqueSignature, clePriveeChiffrement) == 0);
        }
    }

    printf("===== FIN DES TESTS : digest chiffre et signe (%d/%d OK) =====\n", nbOK - okAvant, nbTests - testsAvant);
}

int main(void)
{
    logfp = fopen("logs/testsPhase4.log", "w");

    if (logfp == NULL)
    {
        perror("Ouverture du journal de tests");
        return 1;
    }

    puts("\n==================================================");
    puts("GROUPE 1 : CALCUL DU DIGEST SHA-256");
    puts("==================================================");

    testCalculerSHA();

    puts("\n==================================================");
    puts("GROUPE 2 : SIGNATURE ET VERIFICATION SHA-256");
    puts("==================================================");

    testSignaturesSHA();

    puts("\n==================================================");
    puts("GROUPE 3 : SIGNATURE D'UN DIGEST CHIFFRE");
    puts("==================================================");

    testDigestChiffreSHA();

    if (fclose(logfp) != 0)
    {
        perror("Fermeture du journal de tests");
        return 1;
    }

    puts("\n==================================================");
    int nbEchecs = nbTests - nbOK;
    int codeSortie = nbEchecs == 0 ? 0 : 1;
    printf("BILAN_PHASE phase=4 status=%s passed=%d failed=%d total=%d exit_code=%d\n",
           codeSortie == 0 ? "OK" : "ECHEC",
           nbOK, nbEchecs, nbTests, codeSortie);
    puts("==================================================");

    return codeSortie;
}