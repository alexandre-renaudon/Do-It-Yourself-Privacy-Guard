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
 * @brief Vérifie la sérialisation des hashes et les contrôles d'intégrité.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerHashesEtIntegrite(void)
{
    int okAvant = nbOK;
    Transaction transaction = {0};
    transaction.timestamp = 1;
    transaction.txAmount = 2;
    transaction.typeTx = "N";
    transaction.Key = "K";
    transaction.Signature = "S";
    transaction.adSender[0] = 'A';
    transaction.adReceiver[0] = 'B';
    transaction.comment[0] = 'C';

    verifier("Calcul du txid en double SHA-256 binaire",
             calculerHashTransaction(&transaction) &&
             strcmp((const char *)transaction.txid,
                    "bae01d949dc8bb3df92b563acfddf9f232b8be4623aefc21c5ffd936fea926a4") == 0);

    Slist transactionNoeud = { .info = &transaction, .next = NULL };
    BYTE racine[HASHLENGTH];
    verifier("Racine Merkle d'une transaction egale a son txid",
             calculerRacineMerkle(&transactionNoeud, 1, racine) &&
             memcmp(racine, transaction.txid, HASHLENGTH) == 0);

    BYTE racineVide[HASHLENGTH];
    verifier("Racine Merkle vide est le hash SHA-256 du vide",
             calculerRacineMerkle(NULL, 0, racineVide) &&
             strcmp((const char *)racineVide,
                    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);

    Block premier = {0};
    Block second = {0};
    memset(premier.previousHash, '0', HASHLENGTH - 1);
    premier.previousHash[HASHLENGTH - 1] = '\0';
    memset(premier.merkleTree, '0', HASHLENGTH - 1);
    premier.merkleTree[HASHLENGTH - 1] = '\0';
    memcpy(second.previousHash, premier.previousHash, HASHLENGTH);
    memcpy(second.merkleTree, premier.merkleTree, HASHLENGTH);
    premier.index = second.index = 1;
    premier.timestamp = second.timestamp = 123;
    premier.nbTx = second.nbTx = 1;
    premier.nonce = second.nonce = 0;
    snprintf(premier.minerName, sizeof(premier.minerName), "%s", "alice|x");
    snprintf(premier.comment, sizeof(premier.comment), "%s", "y");
    snprintf(second.minerName, sizeof(second.minerName), "%s", "alice");
    snprintf(second.comment, sizeof(second.comment), "%s", "x|y");

    int hashesCalculables = minerBloc(&premier, 0) && minerBloc(&second, 0);
    verifier("Separateurs dans les champs ne rendent pas la serialisation ambigue",
             hashesCalculables &&
             memcmp(premier.blockHash, second.blockHash, HASHLENGTH) != 0);

    Block hashMalForme = {0};
    memset(hashMalForme.previousHash, 'x', sizeof(hashMalForme.previousHash));
    memset(hashMalForme.merkleTree, '0', HASHLENGTH - 1);
    hashMalForme.merkleTree[HASHLENGTH - 1] = '\0';
    verifier("Hash de bloc sans terminateur nul refuse sans debordement",
             !minerBloc(&hashMalForme, 0));

    Blockchain blockchain = {0};
    int initialisationOK = initialiserBlockchain(&blockchain, DIFFICULTY);
    verifier("Blockchain genesis valide acceptee par le controle d'integrite",
             initialisationOK && verifierIntegriteBlockchain(&blockchain));

    if (initialisationOK)
    {
        int difficulteInitiale = blockchain.difficulty;
        blockchain.difficulty = -1;
        verifier("Difficulte negative refusee meme avec le seul genesis",
                 !verifierIntegriteBlockchain(&blockchain));
        blockchain.difficulty = SHA256_BLOCK_SIZE * 2 + 1;
        verifier("Difficulte superieure a 64 refusee meme avec le seul genesis",
                 !verifierIntegriteBlockchain(&blockchain));
        blockchain.difficulty = difficulteInitiale;

        Block *genesis = blockchain.blocklist->info;
        memset(genesis->previousHash, 'x', sizeof(genesis->previousHash));
        verifier("Hash precedent genesis mal forme refuse",
                 !verifierIntegriteBlockchain(&blockchain));

        detruireBlockchain(&blockchain);
    }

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
    int nbHashes = testerHashesEtIntegrite();

    printf("\nBILAN PHASE 5 : %d/%d tests reussis\n", nbOK, nbTests);
    printf("  Blockchain : %d tests reussis\n", nbBlockchain);
    printf("  File : %d tests reussis\n", nbFile);
    printf("  Hashs et integrite : %d tests reussis\n", nbHashes);
    return nbOK == nbTests ? 0 : 1;
}
