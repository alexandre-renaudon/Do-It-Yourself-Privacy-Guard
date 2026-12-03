#include "../src/Phase5/phase5.h"

FILE *logfp = NULL;

static int nbTests = 0;
static int nbOK = 0;

/**
 * @brief Enregistre et affiche le résultat d'un test.
 * @param nom Nom descriptif du test.
 * @param condition Résultat à vérifier.
 * @return 1 si le test réussit, 0 sinon.
 */
static int verifier(const char *nom, int condition)
{
    nbTests++;
    if (condition)
        nbOK++;

    printf("%s %s\n", condition ? "[OK]" : "[ECHEC]", nom);
    return condition;
}

/**
 * @brief Vérifie que le tableau reçu contient un hash hexadécimal SHA-256.
 * @param hash Hash à vérifier.
 * @return 1 si le format comporte 64 caractères hexadécimaux, 0 sinon.
 */
static int hashHexadecimalValide(const BYTE hash[HASHLENGTH])
{
    if (hash == NULL || strlen((const char *)hash) != HASHLENGTH - 1)
        return 0;

    for (size_t i = 0; i < HASHLENGTH - 1; i++)
    {
        char c = (char)hash[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return 0;
    }

    return 1;
}

/**
 * @brief Vérifie l'initialisation du registre et les attributs du genesis.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerInitialisationBlockchain(void)
{
    int okAvant = nbOK;
    Blockchain blockchain = {0};

    int initialisationOK = initialiserBlockchain(&blockchain, DIFFICULTY);
    verifier("Initialisation de la blockchain", initialisationOK);

    if (initialisationOK)
    {
        verifier("Difficulte conservee", blockchain.difficulty == DIFFICULTY);
        verifier("Un seul bloc apres initialisation", blockchain.nbBlocks == 1);
        verifier("Genesis present dans la liste", blockchain.blocklist != NULL);

        if (blockchain.blocklist != NULL)
        {
            Block *genesis = blockchain.blocklist->info;
            verifier("Genesis a l'index zero", genesis != NULL && genesis->index == 0);
            verifier("Genesis sans transaction", genesis != NULL && genesis->nbTx == 0 && genesis->transactions == NULL);
            verifier("Genesis non mine avec nonce zero", genesis != NULL && genesis->nonce == 0);
            verifier("Hash precedent du genesis rempli de zeros",
                     genesis != NULL && strlen((const char *)genesis->previousHash) == HASHLENGTH - 1 &&
                     strspn((const char *)genesis->previousHash, "0") == HASHLENGTH - 1);
            verifier("Hash de Merkle du genesis valide", genesis != NULL && hashHexadecimalValide(genesis->merkleTree));
            verifier("Hash du genesis valide", genesis != NULL && hashHexadecimalValide(genesis->blockHash));
        }

        detruireBlockchain(&blockchain);
        verifier("Destruction remet la blockchain a zero",
                 blockchain.blocklist == NULL && blockchain.nbBlocks == 0 && blockchain.difficulty == 0);
    }

    Blockchain invalide = {0};
    verifier("Difficulte negative refusee", !initialiserBlockchain(&invalide, -1));
    verifier("Difficulte trop grande refusee", !initialiserBlockchain(&invalide, SHA256_BLOCK_SIZE * 2 + 1));
    verifier("Pointeur blockchain nul refuse", !initialiserBlockchain(NULL, DIFFICULTY));

    return nbOK - okAvant;
}

/**
 * @brief Vérifie l'ajout FIFO, la copie indépendante et le retrait des transactions.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerFileTransactions(void)
{
    int okAvant = nbOK;
    TransactionQueue file = {0};
    initialiserFileTransactions(&file);

    verifier("File initialisee vide", file.front == NULL && file.rear == NULL && file.size == 0);
    verifier("Ajout d'une transaction nulle refuse", !ajouterTransactionFile(&file, NULL));
    verifier("Ajout dans une file nulle refuse", !ajouterTransactionFile(NULL, &(Transaction){0}));
    verifier("Retrait d'une file vide retourne NULL", retirerTransactionFile(&file) == NULL);

    char type1[16] = "NCK";
    char cle1[32] = "cle-publique-1";
    char signature1[32] = "signature-1";
    Transaction premiere = {0};
    premiere.timestamp = 100;
    premiere.txAmount = 10;
    premiere.typeTx = type1;
    premiere.Key = cle1;
    premiere.Signature = signature1;
    snprintf((char *)premiere.adSender, sizeof(premiere.adSender), "%s", "alice");
    snprintf((char *)premiere.adReceiver, sizeof(premiere.adReceiver), "%s", "institution");

    char type2[16] = "RCK";
    char cle2[32] = "cle-publique-2";
    char signature2[32] = "signature-2";
    Transaction seconde = {0};
    seconde.timestamp = 200;
    seconde.txAmount = 5;
    seconde.typeTx = type2;
    seconde.Key = cle2;
    seconde.Signature = signature2;
    snprintf((char *)seconde.adSender, sizeof(seconde.adSender), "%s", "bob");
    snprintf((char *)seconde.adReceiver, sizeof(seconde.adReceiver), "%s", "charlie");

    int ajoutsOK = ajouterTransactionFile(&file, &premiere) &&
                   ajouterTransactionFile(&file, &seconde);
    verifier("Deux transactions ajoutees", ajoutsOK && file.size == 2);

    strcpy(type1, "XXX");
    strcpy(cle1, "cle-modifiee");
    strcpy(signature1, "signature-modifiee");

    Transaction *recue = retirerTransactionFile(&file);
    verifier("Premiere transaction retiree en premier",
             recue != NULL && strcmp(recue->typeTx, "NCK") == 0 &&
             strcmp(recue->Key, "cle-publique-1") == 0 &&
             strcmp(recue->Signature, "signature-1") == 0 &&
             strcmp((const char *)recue->adSender, "alice") == 0 &&
             recue->txAmount == 10);
    detruireTransaction(recue);
    verifier("Une transaction reste dans la file", file.size == 1 && file.front == file.rear);

    recue = retirerTransactionFile(&file);
    verifier("Seconde transaction retiree ensuite",
             recue != NULL && strcmp(recue->typeTx, "RCK") == 0 &&
             strcmp(recue->Key, "cle-publique-2") == 0 &&
             recue->txAmount == 5);
    detruireTransaction(recue);
    verifier("File vide apres les deux retraits",
             file.size == 0 && file.front == NULL && file.rear == NULL);
    verifier("Retrait supplementaire retourne NULL", retirerTransactionFile(&file) == NULL);

    Transaction sansChampsOptionnels = {0};
    verifier("Transaction avec champs textuels NULL acceptee",
             ajouterTransactionFile(&file, &sansChampsOptionnels));
    detruireFileTransactions(&file);
    verifier("Destruction de file vide et reinitialisee",
             file.size == 0 && file.front == NULL && file.rear == NULL);

    return nbOK - okAvant;
}

/**
 * @brief Exécute les tests d'initialisation et de gestion de la file Phase 5.
 * @return 0 si tous les tests réussissent, 1 sinon.
 */
int main(void)
{
    puts("\n===== PHASE 5 : INITIALISATION ET FILE DE TRANSACTIONS =====");

    int nbBlockchain = testerInitialisationBlockchain();
    int nbFile = testerFileTransactions();

    printf("\nBILAN PHASE 5 : %d/%d tests reussis\n", nbOK, nbTests);
    printf("  Blockchain : %d tests reussis\n", nbBlockchain);
    printf("  File : %d tests reussis\n", nbFile);
    return nbOK == nbTests ? 0 : 1;
}
