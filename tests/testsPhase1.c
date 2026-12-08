#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../src/outils/rsa_common_header.h"
#include "../src/Phase1/phase1.h"
#include "../src/outils/utils.h"

FILE* logfp;

#define MAX_PRIME_PHASE1 10000

static int fichiersIdentiques(const char *fichier1, const char *fichier2)
{
    FILE *f1 = fopen(fichier1, "rb");
    FILE *f2 = fopen(fichier2, "rb");

    if (f1 == NULL || f2 == NULL)
    {
        if (f1 != NULL)
            fclose(f1);
        if (f2 != NULL)
            fclose(f2);
        return 0;
    }

    int c1;
    int c2;

    do
    {
        c1 = fgetc(f1);
        c2 = fgetc(f2);

        if (c1 != c2)
        {
            fclose(f1);
            fclose(f2);
            return 0;
        }
    } while (c1 != EOF);

    fclose(f1);
    fclose(f2);
    return 1;
}

static int ecrireFichier(const char *nomFichier, const void *donnees, size_t taille)
{
    FILE *f = fopen(nomFichier, "wb");

    if (f == NULL)
    {
        perror("erreur fopen");
        return 0;
    }

    if (taille > 0 && fwrite(donnees, 1, taille, f) != taille)
    {
        fprintf(stderr, "erreur lors de l'ecriture de %s\n", nomFichier);
        fclose(f);
        return 0;
    }

    fclose(f);
    return 1;
}

static int testerFichierRSA(const char *nomTest, const char *fichierOriginal, const char *fichierChiffre,const char *fichierDechiffre, const void *donnees, size_t taille, const keyPair_t *keyPair)
{
    if (!ecrireFichier(fichierOriginal, donnees, taille))
    {
        printf("[ECHEC] %s : creation du fichier impossible\n", nomTest);
        return 0;
    }

    chiffrerFichier(fichierOriginal, fichierChiffre, keyPair->pubKey);
    dechiffrerFichier(fichierChiffre, fichierDechiffre, keyPair->privKey);

    if (fichiersIdentiques(fichierOriginal, fichierDechiffre))
    {
        printf("[OK] %s\n", nomTest);
        return 1;
    }

    printf("[ECHEC] %s\n", nomTest);
    return 0;
}

static int testerBase64AllerRetour(const char *nomTest, const void *donnees, size_t taille, const char *base64Attendu)
{
    size_t tailleEncodee;
    char *encode = base64_encode((const unsigned char *)donnees, taille, &tailleEncodee);

    if (encode == NULL)
    {
        printf("[ECHEC] %s : encodage impossible\n", nomTest);
        return 0;
    }

    int base64Correct = 1;

    if (base64Attendu != NULL)
    {
        encode[tailleEncodee] = '\0';
        base64Correct = strcmp(encode, base64Attendu) == 0;
    }

    size_t tailleDecodee;
    unsigned char *decode = base64_decode(encode, tailleEncodee, &tailleDecodee);

    int allerRetourCorrect = decode != NULL && tailleDecodee == taille && memcmp(donnees, decode, taille) == 0;

    free(encode);
    free(decode);

    if (base64Correct && allerRetourCorrect)
    {
        printf("[OK] %s\n", nomTest);
        return 1;
    }

    printf("[ECHEC] %s\n", nomTest);
    return 0;
}

static int premierPourTest(uint64_t nombre)
{
    if (nombre < 2)
    {
        return 0;
    }

    if (nombre % 2 == 0)
    {
        return nombre == 2;
    }

    for (uint64_t diviseur = 3; diviseur <= nombre / diviseur; diviseur += 2)
    {
        if (nombre % diviseur == 0)
        {
            return 0;
        }
    }

    return 1;
}

static void testMAXPRIME()
{
    uint64_t valeursMax[] = {
        60000,
        65000,
        70000,
        80000,
        100000,
        150000
    };

    int nbValeurs = sizeof(valeursMax) / sizeof(valeursMax[0]);
    int nbEssais = 100;

    printf("\n===== TEST MAXPRIME =====\n\n");

    for (int i = 0; i < nbValeurs; i++)
    {
        int nbEchecs = 0;

        for (int j = 0; j < nbEssais; j++)
        {
            rsaKey_t pubKey;
            rsaKey_t priKey;
            fprintf(logfp,"\n");
            genKeysRabin(&pubKey, &priKey, valeursMax[i]);

            uint8_t original = 'A';

            uint64_t chiffre = chiffrerCaractere(original, pubKey);

            uint8_t resultat = dechiffrerCaractere(chiffre, priKey);

            if (original != resultat)
            {
                fprintf(logfp,"=====================ECHEC=====================\n");
                nbEchecs++;
            }
        }

        printf("MAXPRIME = %llu : %d echecs sur %d\n", (unsigned long long) valeursMax[i], nbEchecs, nbEssais);
    }
}

static int testPhase10(keyPair_t *keyPair)
{
    int nbEchecs = 0;

    printf("\n========== TEST PHASE 1.0 ==========\n");

    genKeysRabin(&(keyPair->pubKey), &(keyPair->privKey), MAX_PRIME_PHASE1);

    /* ----- Affichage des clés ----- */
    printf("\n--- Affichage des clés ---\n");
    printf("Clé publique :\n");
    afficherCle(keyPair->pubKey);
    printf("Clé privée :\n");
    afficherCle(keyPair->privKey);

    /* ----- Sauvegarde / chargement ----- */
    printf("\n--- Sauvegarde / chargement des clés ---\n");

    sauverCles("./fichiers/cles_test.txt", keyPair);

    keyPair_t paireChargee;
    chargerCles("./fichiers/cles_test.txt", &paireChargee);

    if (keyPair->pubKey.E == paireChargee.pubKey.E &&
        keyPair->pubKey.N == paireChargee.pubKey.N &&
        keyPair->privKey.E == paireChargee.privKey.E &&
        keyPair->privKey.N == paireChargee.privKey.N)
    {
        printf("[OK] Sauvegarde / chargement des clés\n");
    }
    else
    {
        printf("[ECHEC] Sauvegarde / chargement des clés\n");
        nbEchecs++;
    }

    /* ----- Plusieurs paires de clés ----- */
    printf("\n--- Chiffrement / déchiffrement sur plusieurs clés ---\n");

    const int nbPaires = 10;
    int nbErreurs = 0;
    int nbPairesFacteursInvalides = 0;

    for (int i = 0; i < nbPaires; i++)
    {
        rsaKey_t pubTest;
        rsaKey_t priTest;
        genKeysRabin(&pubTest, &priTest, MAX_PRIME_PHASE1);

        uint64_t facteur = 17;
        while (facteur <= pubTest.N / facteur && pubTest.N % facteur != 0)
        {
            facteur += 2;
        }

        if (facteur > pubTest.N / facteur)
        {
            nbPairesFacteursInvalides++;
        }
        else
        {
            uint64_t autreFacteur = pubTest.N / facteur;
            if (facteur == autreFacteur ||
                !premierPourTest(facteur) ||
                !premierPourTest(autreFacteur))
            {
                nbPairesFacteursInvalides++;
            }
        }

        for (int valeur = 0; valeur <= 255; valeur++)
        {
            uint8_t original = (uint8_t)valeur;
            uint64_t chiffre = chiffrerCaractere(original, pubTest);
            uint8_t resultat = dechiffrerCaractere(chiffre, priTest);

            if (original != resultat)
            {
                nbErreurs++;
                printf(
                    "[ECHEC] Paire %d : octet %u -> %u\n",
                    i + 1,
                    (unsigned int)original,
                    (unsigned int)resultat);
            }
        }
    }

    if (nbPairesFacteursInvalides == 0)
    {
        printf("[OK] Les %d paires utilisent deux facteurs premiers distincts\n", nbPaires);
    }
    else
    {
        printf("[ECHEC] %d paires ont des facteurs RSA invalides\n", nbPairesFacteursInvalides);
        nbEchecs++;
    }

    if (nbErreurs == 0)
    {
        printf(
            "[OK] Plusieurs clés : %d paires, %d octets testés\n",
            nbPaires,
            nbPaires * 256);
    }
    else
    {
        printf("[ECHEC] Plusieurs clés : %d erreurs\n", nbErreurs);
        nbEchecs += nbErreurs;
    }

    /* ----- Exemple lisible sur un caractère ----- */
    printf("\n--- Chiffrement / déchiffrement d'un caractère ---\n");

    uint8_t caractere = 'A';
    uint64_t chiffre = chiffrerCaractere(caractere, keyPair->pubKey);
    uint8_t dechiffre = dechiffrerCaractere(chiffre, keyPair->privKey);

    printf("Original  : %c\n", caractere);
    printf("Déchiffré : %c\n", dechiffre);

    if (caractere == dechiffre)
    {
        printf("[OK] Test caractère\n");
    }
    else
    {
        printf("[ECHEC] Test caractère\n");
        nbEchecs++;
    }

    return nbEchecs;
}

static int testPhase11(const keyPair_t *keyPair)
{
    printf("\n========== TEST PHASE 1.1 ==========\n\n");

    uint8_t tests[][64] = {"Salut", "Bonjour le monde !", "ete a Toulouse", "été à Toulouse", "1234567890", "!@#$%^&*()"};

    const size_t nbTestsTexte = sizeof(tests) / sizeof(tests[0]);
    int nbEchecs = 0;

    for (size_t i = 0; i < nbTestsTexte; i++)
    {
        size_t taille = strlen((char *)tests[i]) + 1;
        uint64_t chiffre[taille];
        uint8_t dechiffre[taille];

        chiffrerTableau(tests[i], chiffre, (int)taille, keyPair->pubKey);
        dechiffrerTableau(chiffre, dechiffre, (int)taille, keyPair->privKey);

        if (memcmp(tests[i], dechiffre, taille) == 0)
        {
            printf("[OK] Test tableau %zu : %s\n", i + 1, tests[i]);
        }
        else
        {
            printf("[ECHEC] Test tableau %zu : %s\n", i + 1, tests[i]);
            nbEchecs++;
        }
    }

    /* Test avec des octets non imprimables */
    uint8_t donneesBinaires[] = {0, 1, 2, 127, 128, 200, 254, 255};
    const size_t tailleBinaire = sizeof(donneesBinaires);
    uint64_t chiffreBinaire[tailleBinaire];
    uint8_t dechiffreBinaire[tailleBinaire];

    chiffrerTableau(donneesBinaires, chiffreBinaire, (int)tailleBinaire, keyPair->pubKey);

    dechiffrerTableau(chiffreBinaire, dechiffreBinaire, (int)tailleBinaire, keyPair->privKey);

    if (memcmp(donneesBinaires, dechiffreBinaire, tailleBinaire) == 0)
    {
        printf("[OK] Test tableau binaire\n");
    }
    else
    {
        printf("[ECHEC] Test tableau binaire\n");
        nbEchecs++;
    }

    const size_t nbTestsTotal = nbTestsTexte + 1;
    printf( "BILAN PHASE 1.1 : %s (%zu/%zu tests réussis)\n", nbEchecs == 0 ? "OK" : "ECHEC", nbTestsTotal - (size_t)nbEchecs, nbTestsTotal);
    return nbEchecs;
}

static int testPhase12(const keyPair_t *keyPair)
{
    printf("\n========== TEST PHASE 1.2 ==========\n\n");

    int nbEchecs = 0;

    const char message[] = "Bonjour, ceci est un test de chiffrement RSA !";
    const char messageUTF8[] = "été à Toulouse : ça fonctionne même avec des caractères accentués !";
    const uint8_t donneesBinaires[] = {0, 1, 2, 10, 127, 128, 200, 254, 255};

    if (!testerFichierRSA("./fichiers/Fichier texte", "./fichiers/test_texte.txt", "./fichiers/test_texte_chiffre.bin", "./fichiers/test_texte_dechiffre.txt", message, strlen(message), keyPair))
    {
        nbEchecs++;
    }

    if (!testerFichierRSA("./fichiers/Fichier UTF-8", "./fichiers/test_utf8.txt", "./fichiers/test_utf8_chiffre.bin", "./fichiers/test_utf8_dechiffre.txt", messageUTF8, strlen(messageUTF8), keyPair))
    {
        nbEchecs++;
    }

    if (!testerFichierRSA("./fichiers/Fichier binaire", "./fichiers/test_binaire.bin", "./fichiers/test_binaire_chiffre.bin", "./fichiers/test_binaire_dechiffre.bin", donneesBinaires, sizeof(donneesBinaires), keyPair))
    {
        nbEchecs++;
    }

    if (!testerFichierRSA("./fichiers/Fichier vide", "./fichiers/test_vide.txt", "./fichiers/test_vide_chiffre.bin", "./fichiers/test_vide_dechiffre.txt", NULL, 0, keyPair))
    {
        nbEchecs++;
    }

    const int nbTests = 4;
    printf("BILAN PHASE 1.2 : %s (%d/%d tests réussis)\n", nbEchecs == 0 ? "OK" : "ECHEC", nbTests - nbEchecs, nbTests);
    return nbEchecs;
}

static int testPhase13(rsaKey_t pubKey)
{
    printf("\n========== TEST PHASE 1.3 ==========\n\n");

    int nbEchecs = 0;

    const unsigned char texteBase64[] = "Hi!";
    const uint32_t entier32 = UINT32_C(0x12345678);
    const uint64_t entier64 = UINT64_C(0x123456789ABCDEF0);
    const unsigned char tableau[] = "Bonjour Base64 !";
    const rsaKey_t cleOriginale = pubKey;

    if (!testerBase64AllerRetour("Base64 Hi! -> SGkh -> Hi!", texteBase64, strlen((const char *)texteBase64), "SGkh"))
    {
        nbEchecs++;
    }

    if (!testerBase64AllerRetour("uint32_t -> Base64 -> uint32_t", &entier32, sizeof(entier32), NULL))
    {
        nbEchecs++;
    }

    if (!testerBase64AllerRetour("uint64_t -> Base64 -> uint64_t", &entier64, sizeof(entier64), NULL))
    {
        nbEchecs++;
    }

    if (!testerBase64AllerRetour("Tableau de caractères -> Base64 -> tableau", tableau, strlen((const char *)tableau), NULL))
    {
        nbEchecs++;
    }

    if (!testerBase64AllerRetour("Clé RSA -> Base64 -> clé RSA", &cleOriginale, sizeof(cleOriginale), NULL))
    {
        nbEchecs++;
    }

    /* Test de conversion d'un fichier binaire en Base64 puis retour */
    const uint8_t donneesFichier[] = {0, 1, 2, 10, 127, 128, 200, 254, 255};

    if (!ecrireFichier("./fichiers/test_base64_binaire.bin", donneesFichier, sizeof(donneesFichier)))
    {
        printf("[ECHEC] Fichier binaire -> Base64 -> fichier binaire\n");
        nbEchecs++;
    }
    else
    {
        fichierVersBase64("./fichiers/test_base64_binaire.bin", "./fichiers/test_base64_binaire.b64");

        base64VersFichier("./fichiers/test_base64_binaire.b64", "./fichiers/test_base64_binaire_recup.bin");

        if (fichiersIdentiques("./fichiers/test_base64_binaire.bin", "./fichiers/test_base64_binaire_recup.bin"))
        {
            printf("[OK] Fichier binaire -> Base64 -> fichier binaire\n");
        }
        else
        {
            printf("[ECHEC] Fichier binaire -> Base64 -> fichier binaire\n");
            nbEchecs++;
        }
    }

    base64_cleanup();

    const int nbTests = 6;
    printf("BILAN PHASE 1.3 : %s (%d/%d tests réussis)\n", nbEchecs == 0 ? "OK" : "ECHEC", nbTests - nbEchecs, nbTests);
    return nbEchecs;
}

int main(void)
{
    int nbEchecs = 0;
    const int nbTestsTotal = 2562 + 1 + 7 + 4 + 6;
    srand((unsigned int)time(NULL));

    logfp = openFile("./logs/logfp.log","w");

    keyPair_t *keyPair = malloc(sizeof(keyPair_t));

    nbEchecs += testPhase10(keyPair);
    testMAXPRIME();
    nbEchecs += testPhase11(keyPair);
    nbEchecs += testPhase12(keyPair);
    nbEchecs += testPhase13(keyPair->pubKey);

    free(keyPair);
    closeFile(logfp);

    int codeSortie = nbEchecs == 0 ? 0 : 1;
    printf("\nBILAN_PHASE phase=1 status=%s passed=%d failed=%d total=%d exit_code=%d\n",
           codeSortie == 0 ? "OK" : "ECHEC",
           nbTestsTotal - nbEchecs, nbEchecs, nbTestsTotal, codeSortie);
    return codeSortie;
}
