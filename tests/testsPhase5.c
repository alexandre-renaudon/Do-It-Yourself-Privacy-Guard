#include "../src/Phase5/phase5.h"

FILE *logfp = NULL;

static int verifier(const char *nom, int condition)
{
    printf("%s %s\n", condition ? "[OK]" : "[ECHEC]", nom);
    return condition;
}

int main(void)
{
    Blockchain blockchain = {0};
    Block bloc = {0};
    Transaction transaction = {0};
    Account compte = {0};

    blockchain.difficulty = DIFFICULTY;
    blockchain.nbBlocks = 1;
    blockchain.blocklist = NULL;

    bloc.index = 0;
    bloc.nbTx = 1;
    bloc.nonce = 0;

    transaction.timestamp = 1;
    transaction.txAmount = 10;
    transaction.typeTx = "NCK";
    transaction.Key = "cle-publique";

    compte.solde = 100;
    snprintf(compte.user, sizeof(compte.user), "%s", "utilisateur-test");

    puts("Tests de fumee des structures Phase 5 (pas de tests blockchain fonctionnels)");

    int reussites = 0;
    reussites += verifier("Blockchain : difficulte et nombre de blocs", blockchain.difficulty == DIFFICULTY && blockchain.nbBlocks == 1);
    reussites += verifier("Bloc : index, transactions et nonce", bloc.index == 0 && bloc.nbTx == 1 && bloc.nonce == 0);
    reussites += verifier("Transaction : type, cle et montant", strcmp(transaction.typeTx, "NCK") == 0 && strcmp(transaction.Key, "cle-publique") == 0 && transaction.txAmount == 10);
    reussites += verifier("Compte : identifiant et solde", strcmp(compte.user, "utilisateur-test") == 0 && compte.solde == 100);

    printf("BILAN PHASE 5 : %d/4 tests de fumee reussis\n", reussites);
    return reussites == 4 ? 0 : 1;
}