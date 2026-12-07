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

static int lireFlux(FILE *flux, char *tampon, size_t capacite)
{
    if (flux == NULL || tampon == NULL || capacite == 0 ||
        fflush(flux) != 0 || fseek(flux, 0, SEEK_SET) != 0)
        return 0;

    size_t longueur = fread(tampon, 1, capacite - 1, flux);
    if (ferror(flux))
        return 0;

    tampon[longueur] = '\0';
    return 1;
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
    char courriel1[64] = "alice@example.test";
    char clesPubliques1[64] = "cle-signature-alice";
    Transaction premiere = {0};
    premiere.timestamp = 100;
    premiere.txAmount = 10;
    premiere.typeTx = type1;
    premiere.Key = cle1;
    premiere.Signature = signature1;
    premiere.issuerEmail = courriel1;
    premiere.issuerPublicKeys = clesPubliques1;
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
    strcpy(courriel1, "modifie@example.test");
    strcpy(clesPubliques1, "cles-modifiees");

    Transaction *recue = retirerTransactionFile(&file);
    verifier("Premiere transaction retiree en premier",
             recue != NULL && strcmp(recue->typeTx, "NCK") == 0 &&
             strcmp(recue->Key, "cle-publique-1") == 0 &&
             strcmp(recue->Signature, "signature-1") == 0 &&
             strcmp(recue->issuerEmail, "alice@example.test") == 0 &&
             strcmp(recue->issuerPublicKeys, "cle-signature-alice") == 0 &&
             strcmp((const char *)recue->adSender, "alice") == 0 &&
             recue->txAmount == 10);
    FILE *sortieIdentite = tmpfile();
    int affichageIdentiteOK = sortieIdentite != NULL &&
                             afficherIdentiteEmetteur(recue, sortieIdentite);
    if (sortieIdentite != NULL)
    {
        rewind(sortieIdentite);
        char texteIdentite[256];
        size_t longueurIdentite = fread(texteIdentite, 1, sizeof(texteIdentite) - 1, sortieIdentite);
        texteIdentite[longueurIdentite] = '\0';
        affichageIdentiteOK = affichageIdentiteOK &&
                              strstr(texteIdentite, "alice@example.test") != NULL &&
                              strstr(texteIdentite, "cle-signature-alice") != NULL;
        fclose(sortieIdentite);
    }
    verifier("Identite emetteur affichee", affichageIdentiteOK);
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
    BYTE hashSansIdentite[HASHLENGTH];
    memcpy(hashSansIdentite, transaction.txid, HASHLENGTH);
    verifier("Identite emetteur definie et incluse dans le hash",
             definirIdentiteEmetteur(&transaction, "alice@example.test", "cle-signature-alice") &&
             calculerHashTransaction(&transaction) &&
             memcmp(hashSansIdentite, transaction.txid, HASHLENGTH) != 0);
    verifier("Identite emetteur vide refusee sans remplacement",
             !definirIdentiteEmetteur(&transaction, "", "cle-signature-alice") &&
             strcmp(transaction.issuerEmail, "alice@example.test") == 0);
    free(transaction.issuerEmail);
    free(transaction.issuerPublicKeys);
    transaction.issuerEmail = NULL;
    transaction.issuerPublicKeys = NULL;
    calculerHashTransaction(&transaction);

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
 * @brief Construit une transaction de fixture avec champs texte empruntés.
 * @param transaction Stockage de la transaction à initialiser.
 * @param timestamp Horodatage déterministe.
 * @param expediteur Identité du demandeur.
 * @param evenement Code d'événement.
 * @param cle Clé publique de fixture.
 * @param montant Coût associé à la transaction.
 */
static void preparerTransaction(Transaction *transaction, time_t timestamp,
                                const char *expediteur, const char *evenement,
                                const char *cle, long montant)
{
    memset(transaction, 0, sizeof(*transaction));
    transaction->timestamp = timestamp;
    transaction->txAmount = montant;
    transaction->typeTx = (char *)evenement;
    transaction->Key = (char *)cle;
    snprintf((char *)transaction->adSender, sizeof(transaction->adSender), "%s", expediteur);
    snprintf((char *)transaction->adReceiver, sizeof(transaction->adReceiver), "%s", "institution");
}

/**
 * @brief Vérifie les racines Merkle de deux transactions et d'un lot impair.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerArbresMerkle(void)
{
    int okAvant = nbOK;
    Transaction tx1, tx2, tx3;
    preparerTransaction(&tx1, 11, "a", "NCK", "pub-A", 3);
    preparerTransaction(&tx2, 12, "b", "RCK", "pub-B", 4);
    preparerTransaction(&tx3, 13, "c", "NSK", "pub-C", 5);

    Slist noeud3 = { .info = &tx3, .next = NULL };
    Slist noeud2 = { .info = &tx2, .next = &noeud3 };
    Slist noeud1 = { .info = &tx1, .next = &noeud2 };
    BYTE racine[HASHLENGTH];
    noeud2.next = NULL;

    verifier("Racine Merkle de deux transactions conforme au vecteur",
             calculerRacineMerkle(&noeud1, 2, racine) &&
             strcmp((const char *)racine,
                    "5122511ef7c82d1775e4430414614cefa850f93bffe1f33b43c4e3b339814d16") == 0);

    noeud2.next = &noeud3;
    verifier("Racine Merkle impaire duplique la derniere feuille",
             calculerRacineMerkle(&noeud1, 3, racine) &&
             strcmp((const char *)racine,
                    "5a97b37ae767be8f07b30a3f1f9fba8fa982267fb2938872140491e3e3268838") == 0);
    verifier("Nombre de transactions incoherent refuse",
             !calculerRacineMerkle(&noeud1, 4, racine));

    return nbOK - okAvant;
}

/**
 * @brief Vérifie le minage, le découpage en blocs et l'intégrité de la chaîne.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerCreationEtIntegriteBlocs(void)
{
    int okAvant = nbOK;
    Blockchain blockchain = {0};
    TransactionQueue file = {0};
    initialiserFileTransactions(&file);

    int initialisationOK = initialiserBlockchain(&blockchain, 1);
    verifier("Initialisation pour le test de blocs", initialisationOK);
    if (!initialisationOK)
    {
        detruireFileTransactions(&file);
        return nbOK - okAvant;
    }

    for (int i = 0; i < MAXTX + 2; i++)
    {
        char cle[32];
        snprintf(cle, sizeof(cle), "cle-%d", i);
        Transaction transaction;
        preparerTransaction(&transaction, (time_t)(100 + i), "demandeur",
                            "NCK", cle, 10);
        if (!ajouterTransactionFile(&file, &transaction))
        {
            verifier("Preparation des transactions de blocs", 0);
            detruireFileTransactions(&file);
            detruireBlockchain(&blockchain);
            return nbOK - okAvant;
        }
    }
    verifier("File de test contient MAXTX plus deux transactions",
             file.size == (size_t)MAXTX + 2);

    int premierAjout = creerEtAjouterBloc(&blockchain, &file, "mineur-A");
    verifier("Premier bloc mine avec au plus MAXTX transactions", premierAjout);
    verifier("Premier bloc consomme MAXTX transactions",
             premierAjout && blockchain.nbBlocks == 2 &&
             ((Block *)blockchain.blocklist->next->info)->nbTx == MAXTX &&
             file.size == 2);
    int premierLotDansOrdre = premierAjout;
    Block *premierBloc = premierAjout ? blockchain.blocklist->next->info : NULL;
    Slist *transactionNoeud = premierBloc != NULL ? premierBloc->transactions : NULL;
    for (int i = 0; i < MAXTX && premierLotDansOrdre; i++)
    {
        char cleAttendue[32];
        snprintf(cleAttendue, sizeof(cleAttendue), "cle-%d", i);
        Transaction *transaction = transactionNoeud != NULL ? transactionNoeud->info : NULL;
        if (transaction == NULL || strcmp(transaction->Key, cleAttendue) != 0)
            premierLotDansOrdre = 0;
        if (transactionNoeud != NULL)
            transactionNoeud = transactionNoeud->next;
    }
    verifier("Premier bloc contient exactement le premier lot FIFO",
             premierLotDansOrdre && transactionNoeud == NULL);
    int resteDansOrdre = file.size == 2;
    transactionNoeud = file.front;
    for (int i = MAXTX; i < MAXTX + 2 && resteDansOrdre; i++)
    {
        char cleAttendue[32];
        snprintf(cleAttendue, sizeof(cleAttendue), "cle-%d", i);
        Transaction *transaction = transactionNoeud != NULL ? transactionNoeud->info : NULL;
        if (transaction == NULL || strcmp(transaction->Key, cleAttendue) != 0)
            resteDansOrdre = 0;
        if (transactionNoeud != NULL)
            transactionNoeud = transactionNoeud->next;
    }
    verifier("Les transactions au-dela de MAXTX restent en file dans l'ordre",
             resteDansOrdre && transactionNoeud == NULL && file.rear != NULL &&
             file.rear->next == NULL);

    int secondAjout = creerEtAjouterBloc(&blockchain, &file, "mineur-B");
    verifier("Second bloc traite les transactions restantes", secondAjout);
    verifier("File vide et deux blocs de donnees ajoutes",
             secondAjout && file.size == 0 && blockchain.nbBlocks == 3 &&
             ((Block *)blockchain.blocklist->next->next->info)->nbTx == 2);
    int secondLotDansOrdre = secondAjout;
    Block *secondBloc = secondAjout ? blockchain.blocklist->next->next->info : NULL;
    transactionNoeud = secondBloc != NULL ? secondBloc->transactions : NULL;
    for (int i = MAXTX; i < MAXTX + 2 && secondLotDansOrdre; i++)
    {
        char cleAttendue[32];
        snprintf(cleAttendue, sizeof(cleAttendue), "cle-%d", i);
        Transaction *transaction = transactionNoeud != NULL ? transactionNoeud->info : NULL;
        if (transaction == NULL || strcmp(transaction->Key, cleAttendue) != 0)
            secondLotDansOrdre = 0;
        if (transactionNoeud != NULL)
            transactionNoeud = transactionNoeud->next;
    }
    verifier("Second bloc traite exactement les transactions restantes",
             secondLotDansOrdre && transactionNoeud == NULL);
    verifier("Hashes minés respectent la difficulté",
             secondAjout &&
             strspn((const char *)((Block *)blockchain.blocklist->next->info)->blockHash, "0") >= 1 &&
             strspn((const char *)((Block *)blockchain.blocklist->next->next->info)->blockHash, "0") >= 1);
    verifier("Chaîne multi-blocs valide", verifierIntegriteBlockchain(&blockchain));

    Block *bloc1 = blockchain.blocklist->next->info;
    Block *bloc2 = blockchain.blocklist->next->next->info;
    BYTE hashPrecedent[HASHLENGTH];
    memcpy(hashPrecedent, bloc2->previousHash, sizeof(hashPrecedent));
    bloc2->previousHash[0] = bloc2->previousHash[0] == '0' ? '1' : '0';
    verifier("Rupture du chainage detectee", !verifierIntegriteBlockchain(&blockchain));
    memcpy(bloc2->previousHash, hashPrecedent, sizeof(hashPrecedent));

    BYTE hashBloc[HASHLENGTH];
    memcpy(hashBloc, bloc1->blockHash, sizeof(hashBloc));
    bloc1->blockHash[0] = bloc1->blockHash[0] == '0' ? '1' : '0';
    verifier("Hash de bloc modifie detecte", !verifierIntegriteBlockchain(&blockchain));
    memcpy(bloc1->blockHash, hashBloc, sizeof(hashBloc));

    BYTE racine[HASHLENGTH];
    memcpy(racine, bloc1->merkleTree, sizeof(racine));
    bloc1->merkleTree[0] = bloc1->merkleTree[0] == '0' ? '1' : '0';
    verifier("Racine de Merkle modifiee detectee", !verifierIntegriteBlockchain(&blockchain));
    memcpy(bloc1->merkleTree, racine, sizeof(racine));

    Transaction *transactionDuBloc = bloc1->transactions->info;
    char caractereCle = transactionDuBloc->Key[0];
    transactionDuBloc->Key[0] = caractereCle == 'x' ? 'y' : 'x';
    verifier("Contenu de transaction modifie detecte", !verifierIntegriteBlockchain(&blockchain));
    transactionDuBloc->Key[0] = caractereCle;
    verifier("Restauration rend la chaîne valide", verifierIntegriteBlockchain(&blockchain));

    int nbBlocsAvantEchec = blockchain.nbBlocks;
    Slist *noeudsAvantEchec[MAXTX + 2];
    Transaction *transactionsAvantEchec[MAXTX + 2];
    int ajoutFileOK = 1;
    for (int i = 0; i < MAXTX + 2; i++)
    {
        char cle[32];
        snprintf(cle, sizeof(cle), "echec-%d", i);
        Transaction transaction;
        preparerTransaction(&transaction, (time_t)(999 + i), "demandeur",
                            "NCK", cle, 10);
        if (!ajouterTransactionFile(&file, &transaction))
        {
            ajoutFileOK = 0;
            break;
        }
        noeudsAvantEchec[i] = file.rear;
        transactionsAvantEchec[i] = file.rear->info;
    }
    Slist *premierNoeudAvantEchec = file.front;
    Slist *dernierNoeudAvantEchec = file.rear;

    int echecCreationSansMutation = 0;
    if (ajoutFileOK)
    {
        file.front->info = NULL;
        echecCreationSansMutation =
                 !creerEtAjouterBloc(&blockchain, &file, "mineur-C") &&
                 file.size == (size_t)MAXTX + 2 &&
                 file.front == premierNoeudAvantEchec &&
                 file.rear == dernierNoeudAvantEchec &&
                 blockchain.nbBlocks == nbBlocsAvantEchec;
    }
    transactionNoeud = file.front;
    for (int i = 0; i < MAXTX + 2 && echecCreationSansMutation; i++)
    {
        if (transactionNoeud != noeudsAvantEchec[i])
            echecCreationSansMutation = 0;
        if (transactionNoeud != NULL)
            transactionNoeud = transactionNoeud->next;
    }
    if (ajoutFileOK)
        file.front->info = transactionsAvantEchec[0];
    verifier("Echec de creation restitue les transactions selectionnees",
             echecCreationSansMutation && transactionNoeud == NULL);

    blockchain.difficulty = -1;
    int echecSansMutation = ajoutFileOK &&
             !creerEtAjouterBloc(&blockchain, &file, "mineur-C") &&
             file.size == (size_t)MAXTX + 2 &&
             file.front == premierNoeudAvantEchec &&
             file.rear == dernierNoeudAvantEchec &&
             blockchain.nbBlocks == nbBlocsAvantEchec;
    transactionNoeud = file.front;
    for (int i = 0; i < MAXTX + 2 && echecSansMutation; i++)
    {
        char cleAttendue[32];
        snprintf(cleAttendue, sizeof(cleAttendue), "echec-%d", i);
        Transaction *transaction = transactionNoeud != NULL ? transactionNoeud->info : NULL;
        if (transactionNoeud != noeudsAvantEchec[i] ||
            transaction != transactionsAvantEchec[i] ||
            transaction == NULL || strcmp(transaction->Key, cleAttendue) != 0)
            echecSansMutation = 0;
        if (transactionNoeud != NULL)
            transactionNoeud = transactionNoeud->next;
    }
    verifier("Echec de minage restaure le lot selectionne avant le reliquat",
             echecSansMutation && transactionNoeud == NULL);
    blockchain.difficulty = 1;
    detruireFileTransactions(&file);
    detruireBlockchain(&blockchain);
    return nbOK - okAvant;
}

/**
 * @brief Vérifie la création des comptes, les transferts et le règlement des tokens.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerComptesEtTokens(void)
{
    int okAvant = nbOK;
    AccountRegistry registry = {0};

    verifier("Initialisation des comptes", initialiserComptes(&registry));
    verifier("Nombre de comptes utilisateur et institution",
             registry.count == MAX_USERS + 1);
    verifier("Solde initial du premier utilisateur",
             trouverCompte(&registry, "user1") != NULL &&
             trouverCompte(&registry, "user1")->solde == PHASE5_INITIAL_USER_TOKENS);
    verifier("Solde initial du dernier utilisateur",
             trouverCompte(&registry, "user5") != NULL &&
             trouverCompte(&registry, "user5")->solde == PHASE5_INITIAL_USER_TOKENS);
    verifier("Solde initial de l'institution",
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT) != NULL &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 PHASE5_INITIAL_INSTITUTION_TOKENS);
    verifier("Compte inconnu absent", trouverCompte(&registry, "user-inconnu") == NULL);
    verifier("Pointeur nul refuse pour initialiser", !initialiserComptes(NULL));

    verifier("Debit de tokens effectue", debiterTokens(&registry, "user1", 25) &&
             trouverCompte(&registry, "user1")->solde == 75);
    verifier("Debit superieur au solde refuse sans changement",
             !debiterTokens(&registry, "user1", 76) &&
             trouverCompte(&registry, "user1")->solde == 75);
    verifier("Debit de zero refuse", !debiterTokens(&registry, "user1", 0));
    verifier("Credit effectue", crediterTokens(&registry, "user1", 5) &&
             trouverCompte(&registry, "user1")->solde == 80);

    verifier("Transfert utilisateur vers institution",
             transfererTokens(&registry, "user1", PHASE5_INSTITUTION_ACCOUNT, 10) &&
             trouverCompte(&registry, "user1")->solde == 70 &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 PHASE5_INITIAL_INSTITUTION_TOKENS + 10);
    uint32_t soldeUser2 = trouverCompte(&registry, "user2")->solde;
    uint32_t soldeInstitution = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    verifier("Transfert non finançable atomique",
             !transfererTokens(&registry, "user2", PHASE5_INSTITUTION_ACCOUNT, 101) &&
             trouverCompte(&registry, "user2")->solde == soldeUser2 &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde == soldeInstitution);
    verifier("Transfert de zero refuse", !transfererTokens(&registry, "user1", "user2", 0));
    verifier("Transfert vers le meme compte ne modifie pas le solde",
             transfererTokens(&registry, "user1", "user1", 10) &&
             trouverCompte(&registry, "user1")->solde == 70);

    uint32_t balanceAvantDemandeur = trouverCompte(&registry, "user2")->solde;
    uint32_t balanceAvantMineur = trouverCompte(&registry, "user3")->solde;
    uint32_t balanceAvantCaisse = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    verifier("Reglement cout et recompense",
             reglerTransactionTokens(&registry, "user2", "user3", 20, 5) &&
             trouverCompte(&registry, "user2")->solde == balanceAvantDemandeur - 20 &&
             trouverCompte(&registry, "user3")->solde == balanceAvantMineur + 5 &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 balanceAvantCaisse + 15);

    balanceAvantDemandeur = trouverCompte(&registry, "user2")->solde;
    balanceAvantCaisse = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    verifier("Recompense au demandeur geree sans double debit",
             reglerTransactionTokens(&registry, "user2", "user2", 10, 3) &&
             trouverCompte(&registry, "user2")->solde == balanceAvantDemandeur - 7 &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 balanceAvantCaisse + 7);

    balanceAvantDemandeur = trouverCompte(&registry, "user2")->solde;
    balanceAvantMineur = trouverCompte(&registry, "user3")->solde;
    balanceAvantCaisse = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    verifier("Cout superieur au solde refuse atomiquement",
             !reglerTransactionTokens(&registry, "user2", "user3", 1000, 1) &&
             trouverCompte(&registry, "user2")->solde == balanceAvantDemandeur &&
             trouverCompte(&registry, "user3")->solde == balanceAvantMineur &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde == balanceAvantCaisse);
    verifier("Recompense egale au cout refusee",
             !reglerTransactionTokens(&registry, "user2", "user3", 10, 10));
    verifier("Institution ne peut pas etre demandeur ou mineur",
             !reglerTransactionTokens(&registry, PHASE5_INSTITUTION_ACCOUNT,
                                      "user3", 10, 1) &&
             !reglerTransactionTokens(&registry, "user2",
                                      PHASE5_INSTITUTION_ACCOUNT, 10, 1));

    Account *user4 = trouverCompte(&registry, "user4");
    user4->solde = UINT32_MAX;
    balanceAvantDemandeur = trouverCompte(&registry, "user2")->solde;
    balanceAvantCaisse = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    verifier("Depassement de solde refuse sans modifier les comptes",
             !reglerTransactionTokens(&registry, "user2", "user4", 10, 5) &&
             trouverCompte(&registry, "user2")->solde == balanceAvantDemandeur &&
             trouverCompte(&registry, "user4")->solde == UINT32_MAX &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde == balanceAvantCaisse);

    user4->solde = UINT32_MAX;
    verifier("Credit provoquant un overflow refuse",
             !crediterTokens(&registry, "user4", 1) &&
             trouverCompte(&registry, "user4")->solde == UINT32_MAX);

    return nbOK - okAvant;
}

/**
 * @brief Vérifie la validation payante, le minage aléatoire et le règlement.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerTraitementEconomique(void)
{
    int okAvant = nbOK;
    AccountRegistry registry = {0};
    TransactionQueue file = {0};
    Blockchain blockchain = {0};
    initialiserFileTransactions(&file);

    int initialisationOK = initialiserComptes(&registry) &&
                           initialiserBlockchain(&blockchain, 0);
    verifier("Initialisation du traitement economique", initialisationOK);
    if (!initialisationOK)
    {
        detruireFileTransactions(&file);
        detruireBlockchain(&blockchain);
        return nbOK - okAvant;
    }

    Transaction transaction;
    preparerTransaction(&transaction, 1000, "user1", "NCK", "cle-valide", 10);
    verifier("Soumission valide debite le cout fixe",
             soumettreTransaction(&blockchain, &registry, &file, &transaction) &&
             trouverCompte(&registry, "user1")->solde ==
                 PHASE5_INITIAL_USER_TOKENS - PHASE5_TRANSACTION_COST &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 PHASE5_INITIAL_INSTITUTION_TOKENS + PHASE5_TRANSACTION_COST &&
             file.size == 1);

    uint32_t soldeUser2AvantEvenements = trouverCompte(&registry, "user2")->solde;
    Transaction invalide;
    preparerTransaction(&invalide, 1001, "user2", "RCK", "cle-valide", 10);
    verifier("Revocation en attente par un autre proprietaire refusee",
             !soumettreTransaction(&blockchain, &registry, &file, &invalide) &&
             trouverCompte(&registry, "user2")->solde == soldeUser2AvantEvenements &&
             file.size == 1);

    static const char *autresEvenements[] = {"RCK", "NSK", "RSK"};
    int evenementsAcceptes = 1;
    for (size_t i = 0; i < sizeof(autresEvenements) / sizeof(autresEvenements[0]); i++)
    {
        const char *emetteur = (i == 0) ? "user1" : "user2";
        const char *cle = (i == 0) ? "cle-valide" : "cle-signature";
        preparerTransaction(&transaction, (time_t)(1001 + i), emetteur,
                            autresEvenements[i], cle, PHASE5_TRANSACTION_COST);
        if (!soumettreTransaction(&blockchain, &registry, &file, &transaction))
            evenementsAcceptes = 0;
    }
    verifier("Les quatre evenements autorises sont acceptes",
             evenementsAcceptes && file.size == 4);

    uint32_t soldeUser2 = trouverCompte(&registry, "user2")->solde;
    uint32_t soldeInstitution = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    preparerTransaction(&invalide, 1001, "user3", "RCK", "cle-inconnue", 10);
    verifier("Revocation d'une cle inconnue refusee sans debit",
             !soumettreTransaction(&blockchain, &registry, &file, &invalide) &&
             trouverCompte(&registry, "user3")->solde == PHASE5_INITIAL_USER_TOKENS &&
             file.size == 4);

    uint32_t soldeUser1 = trouverCompte(&registry, "user1")->solde;
    preparerTransaction(&invalide, 1001, "user1", "RCK", "cle-valide", 10);
    verifier("Double revocation d'une cle en attente refusee",
             !soumettreTransaction(&blockchain, &registry, &file, &invalide) &&
             trouverCompte(&registry, "user1")->solde == soldeUser1 &&
             file.size == 4);

    preparerTransaction(&invalide, 1001, "user2", "AUTRE", "cle", 10);
    verifier("Evenement non autorise refuse sans debit",
             !soumettreTransaction(&blockchain, &registry, &file, &invalide) &&
             trouverCompte(&registry, "user2")->solde == soldeUser2 &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde == soldeInstitution &&
             file.size == 4);

    preparerTransaction(&invalide, 1002, "user-inconnu", "RCK", "cle", 10);
    verifier("Demandeur inconnu refuse", !soumettreTransaction(&blockchain, &registry, &file, &invalide));
    preparerTransaction(&invalide, 1003, "user2", "NSK", "cle", 9);
    verifier("Montant different du cout refuse", !soumettreTransaction(&blockchain, &registry, &file, &invalide));
    preparerTransaction(&invalide, 1004, "user2", "RSK", "", 10);
    verifier("Cle publique vide refuse", !soumettreTransaction(&blockchain, &registry, &file, &invalide));
    preparerTransaction(&invalide, 1005, "user2", "RCK", "cle", 10);
    snprintf((char *)invalide.adReceiver, sizeof(invalide.adReceiver), "%s", "user3");
    verifier("Destinataire autre que l'institution refuse",
             !soumettreTransaction(&blockchain, &registry, &file, &invalide));

    trouverCompte(&registry, "user2")->solde = PHASE5_TRANSACTION_COST - 1;
    preparerTransaction(&invalide, 1006, "user2", "NCK", "cle-insuffisante", 10);
    verifier("Solde insuffisant refuse sans debit",
             !soumettreTransaction(&blockchain, &registry, &file, &invalide) &&
             trouverCompte(&registry, "user2")->solde == PHASE5_TRANSACTION_COST - 1 &&
             file.size == 4);
    trouverCompte(&registry, "user2")->solde = PHASE5_INITIAL_USER_TOKENS;

    uint32_t soldesAvantTraitement[MAX_USERS];
    for (size_t i = 0; i < MAX_USERS; i++)
    {
        char nom[MAX_STRING];
        snprintf(nom, sizeof(nom), "user%zu", i + 1);
        soldesAvantTraitement[i] = trouverCompte(&registry, nom)->solde;
    }
    soldeInstitution = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    int blocsAvantTraitement = blockchain.nbBlocks;

    verifier("Traitement ajoute un bloc et vide le lot",
             traiterTransactionsEnAttente(&blockchain, &file, &registry) &&
             file.size == 0 && blockchain.nbBlocks == blocsAvantTraitement + 1);

    Block *bloc = blockchain.blocklist->next->info;
    int mineurValide = 0;
    size_t indexMineur = 0;
    for (size_t i = 0; i < MAX_USERS; i++)
    {
        char nom[MAX_STRING];
        snprintf(nom, sizeof(nom), "user%zu", i + 1);
        if (strcmp(bloc->minerName, nom) == 0)
        {
            mineurValide = 1;
            indexMineur = i;
            verifier("Un utilisateur a ete choisi comme mineur aleatoire",
                     strcmp(bloc->minerName, nom) == 0);
            break;
        }
    }
    verifier("Le bloc contient les transactions valides", bloc->nbTx == 4);
    verifier("La recompense est creditee et le cout reste a l'institution",
             mineurValide &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 soldeInstitution - PHASE5_MINER_REWARD &&
             trouverCompte(&registry, bloc->minerName)->solde ==
                 soldesAvantTraitement[indexMineur] +
                 PHASE5_MINER_REWARD);
    verifier("Blockchain economique valide", verifierIntegriteBlockchain(&blockchain));

    time_t dateCreation = (time_t)-1;
    verifier("Date de declaration connue retrouvee pour une cle revoquee",
             obtenirDateCreationCle(&blockchain, "cle-valide", "NCK", &dateCreation) &&
             dateCreation == (time_t)1000);
    verifier("Date de declaration NSK retrouvee",
             obtenirDateCreationCle(&blockchain, "cle-signature", "NSK", &dateCreation) &&
             dateCreation == (time_t)1002);
    dateCreation = (time_t)-1;
    verifier("Date absente pour une cle inconnue",
             !obtenirDateCreationCle(&blockchain, "cle-inconnue", "NCK", &dateCreation) &&
             dateCreation == (time_t)0);
    verifier("Type de declaration invalide refuse",
             !obtenirDateCreationCle(&blockchain, "cle-valide", "RCK", &dateCreation));
    verifier("Pointeur de date nul refuse",
             !obtenirDateCreationCle(&blockchain, "cle-valide", "NCK", NULL));

    Transaction echecMinage;
    preparerTransaction(&echecMinage, 1007, "user3", "NCK", "cle-echec", 10);
    int ajoutEchecOK = soumettreTransaction(&blockchain, &registry, &file, &echecMinage);
    uint32_t institutionApresDebit = trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde;
    uint32_t soldesAvantEchec[MAX_USERS];
    for (size_t i = 0; i < MAX_USERS; i++)
    {
        char nom[MAX_STRING];
        snprintf(nom, sizeof(nom), "user%zu", i + 1);
        soldesAvantEchec[i] = trouverCompte(&registry, nom)->solde;
    }
    blocsAvantTraitement = blockchain.nbBlocks;
    Transaction *transactionEnFile = file.front->info;
    strcpy(transactionEnFile->typeTx, "RCK");
    verifier("Revocation invalide refusee avant le minage",
             !traiterTransactionsEnAttente(&blockchain, &file, &registry) &&
             file.size == 1 && blockchain.nbBlocks == blocsAvantTraitement &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 institutionApresDebit);
    strcpy(transactionEnFile->typeTx, "NCK");

    blockchain.difficulty = -1;
    verifier("Echec de minage conserve file et annule recompense",
             ajoutEchecOK &&
             !traiterTransactionsEnAttente(&blockchain, &file, &registry) &&
             file.size == 1 && blockchain.nbBlocks == blocsAvantTraitement &&
             trouverCompte(&registry, PHASE5_INSTITUTION_ACCOUNT)->solde ==
                 institutionApresDebit);
    int soldesRestaures = 1;
    for (size_t i = 0; i < MAX_USERS; i++)
    {
        char nom[MAX_STRING];
        snprintf(nom, sizeof(nom), "user%zu", i + 1);
        if (trouverCompte(&registry, nom)->solde != soldesAvantEchec[i])
            soldesRestaures = 0;
    }
    verifier("Tous les soldes sont restaures apres l'echec", soldesRestaures);

    detruireFileTransactions(&file);
    detruireBlockchain(&blockchain);
    return nbOK - okAvant;
}

/**
 * @brief Vérifie les fonctions de consultation de la blockchain et des clés.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerFonctionsConsultation(void)
{
    int okAvant = nbOK;
    AccountRegistry registry = {0};
    TransactionQueue file = {0};
    Blockchain blockchain = {0};
    initialiserFileTransactions(&file);

    int initialisationOK = initialiserComptes(&registry) &&
                           initialiserBlockchain(&blockchain, 0);
    verifier("Initialisation des donnees de consultation", initialisationOK);
    if (!initialisationOK)
    {
        detruireFileTransactions(&file);
        detruireBlockchain(&blockchain);
        return nbOK - okAvant;
    }

    Transaction transaction;
    preparerTransaction(&transaction, 101, "user1", "NCK", "cle-consultation", 10);
    int identiteOK = definirIdentiteEmetteur(&transaction, "user1@example.test",
                                             "cle-publique-user1");
    int soumissionsOK = identiteOK &&
                        soumettreTransaction(&blockchain, &registry, &file, &transaction);
    free(transaction.issuerEmail);
    free(transaction.issuerPublicKeys);

    preparerTransaction(&transaction, 102, "user1", "RCK", "cle-consultation", 10);
    soumissionsOK = soumissionsOK &&
                    soumettreTransaction(&blockchain, &registry, &file, &transaction);
    preparerTransaction(&transaction, 103, "user1", "NCK", "cle-consultation", 10);
    soumissionsOK = soumissionsOK &&
                    soumettreTransaction(&blockchain, &registry, &file, &transaction);
    preparerTransaction(&transaction, 104, "user2", "NSK", "cle-signature", 10);
    soumissionsOK = soumissionsOK &&
                    soumettreTransaction(&blockchain, &registry, &file, &transaction);
    preparerTransaction(&transaction, 105, "user2", "NCK", "cle-revoquee", 10);
    soumissionsOK = soumissionsOK &&
                    soumettreTransaction(&blockchain, &registry, &file, &transaction);
    verifier("Historique de consultation soumis", soumissionsOK && file.size == 5);

    int premierBlocOK = soumissionsOK &&
                        traiterTransactionsEnAttente(&blockchain, &file, &registry);
    preparerTransaction(&transaction, 106, "user2", "RCK", "cle-revoquee", 10);
    int revocationOK = premierBlocOK &&
                       soumettreTransaction(&blockchain, &registry, &file, &transaction) &&
                       traiterTransactionsEnAttente(&blockchain, &file, &registry);
    verifier("Historique de consultation mine sur deux blocs",
             revocationOK && blockchain.nbBlocks == 3 && file.size == 0);

    char proprietaire[HASHLENGTH];
    verifier("Recherche du proprietaire d'une cle active",
             rechercherProprietaireCle(&blockchain, "cle-consultation", "NCK", proprietaire) &&
             strcmp(proprietaire, "user1") == 0);
    verifier("Recherche du proprietaire d'une cle de signature",
             rechercherProprietaireCle(&blockchain, "cle-signature", "NSK", proprietaire) &&
             strcmp(proprietaire, "user2") == 0);
    memset(proprietaire, 'x', sizeof(proprietaire));
    verifier("Cle inconnue sans proprietaire",
             !rechercherProprietaireCle(&blockchain, "cle-inconnue", "NCK", proprietaire) &&
             proprietaire[0] == '\0');
    verifier("Cle revoquee sans proprietaire actif",
             !rechercherProprietaireCle(&blockchain, "cle-revoquee", "NCK", proprietaire) &&
             proprietaire[0] == '\0');
    verifier("Type invalide refuse pour la recherche de proprietaire",
             !rechercherProprietaireCle(&blockchain, "cle-consultation", "RCK", proprietaire));
    verifier("Pointeur proprietaire nul refuse",
             !rechercherProprietaireCle(&blockchain, "cle-consultation", "NCK", NULL));

    int revoquee = -1;
    verifier("Cle active signalee non revoquee",
             cleEstRevoquee(&blockchain, "cle-consultation", "NCK", &revoquee) &&
             revoquee == 0);
    verifier("Cle revoquee signalee revoquee",
             cleEstRevoquee(&blockchain, "cle-revoquee", "NCK", &revoquee) &&
             revoquee == 1);
    revoquee = -1;
    verifier("Cle inconnue refusee et sortie reinitialisee",
             !cleEstRevoquee(&blockchain, "cle-inconnue", "NCK", &revoquee) &&
             revoquee == 0);
    verifier("Type invalide refuse pour l'etat de revocation",
             !cleEstRevoquee(&blockchain, "cle-consultation", "RCK", &revoquee));
    verifier("Pointeur d'etat nul refuse",
             !cleEstRevoquee(&blockchain, "cle-consultation", "NCK", NULL));

    time_t dateCreation = (time_t)-1;
    verifier("Date de la declaration la plus recente retournee",
             obtenirDateCreationCle(&blockchain, "cle-consultation", "NCK", &dateCreation) &&
             dateCreation == (time_t)103);
    verifier("Date de declaration conservee apres revocation",
             obtenirDateCreationCle(&blockchain, "cle-revoquee", "NCK", &dateCreation) &&
             dateCreation == (time_t)105);
    dateCreation = (time_t)-1;
    verifier("Date d'une cle inconnue refusee",
             !obtenirDateCreationCle(&blockchain, "cle-inconnue", "NCK", &dateCreation) &&
             dateCreation == (time_t)0);
    verifier("Pointeur de date nul refuse",
             !obtenirDateCreationCle(&blockchain, "cle-consultation", "NCK", NULL));

    FILE *sortieListe = tmpfile();
    int listeOK = sortieListe != NULL &&
                  afficherClesUtilisateur(&blockchain, "user2", sortieListe);
    char listeCapturee[2048];
    listeOK = listeOK && lireFlux(sortieListe, listeCapturee, sizeof(listeCapturee));
    verifier("Liste des cles contient les cles valides et revoquees",
             listeOK &&
             strstr(listeCapturee, "cle-signature") != NULL &&
             strstr(listeCapturee, "cle-revoquee") != NULL &&
             strstr(listeCapturee, "REVOQUEE") != NULL &&
             strstr(listeCapturee, "VALIDE") != NULL);
    if (sortieListe != NULL)
        fclose(sortieListe);

    FILE *sortieSansCle = tmpfile();
    int listeSansCleOK = sortieSansCle != NULL &&
                         afficherClesUtilisateur(&blockchain, "user3", sortieSansCle);
    char listeSansCleCapturee[256];
    listeSansCleOK = listeSansCleOK &&
                     lireFlux(sortieSansCle, listeSansCleCapturee, sizeof(listeSansCleCapturee));
    verifier("Utilisateur sans cle signale sans erreur",
             listeSansCleOK && strstr(listeSansCleCapturee, "Aucune clef") != NULL);
    if (sortieSansCle != NULL)
        fclose(sortieSansCle);

    verifier("Liste de cles refuse les parametres invalides",
             !afficherClesUtilisateur(&blockchain, NULL, stdout) &&
             !afficherClesUtilisateur(&blockchain, "user2", NULL));

    FILE *sortieBlockchain = tmpfile();
    int affichageBlockchainOK = sortieBlockchain != NULL &&
                                afficherBlockchain(&blockchain, sortieBlockchain);
    char blockchainCapturee[8192];
    affichageBlockchainOK = affichageBlockchainOK &&
                            lireFlux(sortieBlockchain, blockchainCapturee,
                                     sizeof(blockchainCapturee));
    verifier("Affichage complet contient les blocs et l'identite emetteur",
             affichageBlockchainOK &&
             strstr(blockchainCapturee, "===== Bloc 0 =====") != NULL &&
             strstr(blockchainCapturee, "===== Bloc 1 =====") != NULL &&
             strstr(blockchainCapturee, "===== Bloc 2 =====") != NULL &&
             strstr(blockchainCapturee, "user1@example.test") != NULL &&
             strstr(blockchainCapturee, "cle-publique-user1") != NULL &&
             strstr(blockchainCapturee, "NCK") != NULL);
    if (sortieBlockchain != NULL)
        fclose(sortieBlockchain);

    FILE *sortieBloc = tmpfile();
    int affichageBlocOK = sortieBloc != NULL &&
                          afficherBloc(&blockchain, 2, sortieBloc);
    char blocCapture[4096];
    affichageBlocOK = affichageBlocOK &&
                      lireFlux(sortieBloc, blocCapture, sizeof(blocCapture));
    verifier("Affichage d'un bloc cible uniquement celui demande",
             affichageBlocOK &&
             strstr(blocCapture, "===== Bloc 2 =====") != NULL &&
             strstr(blocCapture, "===== Bloc 1 =====") == NULL &&
             strstr(blocCapture, "cle-revoquee") != NULL);
    if (sortieBloc != NULL)
        fclose(sortieBloc);

    verifier("Affichage d'un bloc inexistant et parametres invalides refuses",
             !afficherBloc(&blockchain, 99, stdout) &&
             !afficherBloc(NULL, 0, stdout) &&
             !afficherBlockchain(NULL, stdout) &&
             !afficherBlockchain(&blockchain, NULL));

    detruireFileTransactions(&file);
    detruireBlockchain(&blockchain);
    return nbOK - okAvant;
}

/**
 * @brief Vérifie la boucle Phase 5 sur une session utilisateur simulée.
 * @return Nombre de tests réussis dans ce groupe.
 */
static int testerBouclePhase5(void)
{
    int okAvant = nbOK;
    FILE *entree = tmpfile();
    FILE *sortie = tmpfile();
    FILE *erreur = tmpfile();

    if (entree == NULL || sortie == NULL || erreur == NULL)
    {
        verifier("Creation des flux de test de la boucle", 0);
        if (entree != NULL)
            fclose(entree);
        if (sortie != NULL)
            fclose(sortie);
        if (erreur != NULL)
            fclose(erreur);
        return nbOK - okAvant;
    }

    int preparationOK =
        fputs("9\n1\nuser1\n1\ncle-boucle\nalice@example.test\ncle-signature-user1\n"
              "3\n0\n1\n", entree) >= 0 &&
        fflush(entree) == 0;
    rewind(entree);
    verifier("Preparation de la session interactive simulee", preparationOK);

    int boucleOK = preparationOK && bouclePhase5(entree, sortie, erreur);
    verifier("La boucle Phase 5 termine normalement", boucleOK);

    char sortieCapturee[4096];
    if (fflush(sortie) != 0 || fseek(sortie, 0, SEEK_SET) != 0)
    {
        verifier("Lecture de la sortie de la boucle", 0);
    }
    else
    {
        size_t longueur = fread(sortieCapturee, 1, sizeof(sortieCapturee) - 1, sortie);
        sortieCapturee[longueur] = '\0';
        verifier("La boucle refuse le choix invalide puis accepte la demande",
                 strstr(sortieCapturee, "Demande NCK acceptee") != NULL);
        verifier("La boucle affiche les comptes et les soldes",
                 strstr(sortieCapturee, "Soldes :") != NULL &&
                 strstr(sortieCapturee, "user1") != NULL);
        verifier("La boucle traite les transactions en attente",
                 strstr(sortieCapturee, "Bloc 1 mine par") != NULL &&
                 strstr(sortieCapturee, "0 transaction(s) restent en attente") != NULL);
        verifier("La sortie propose de miner avant d'abandonner les demandes",
                 strstr(sortieCapturee, "miner tout avant de quitter") != NULL);
    }

    char erreursCapturees[512];
    rewind(erreur);
    size_t longueurErreurs = fread(erreursCapturees, 1, sizeof(erreursCapturees) - 1, erreur);
    erreursCapturees[longueurErreurs] = '\0';
    verifier("La boucle signale les choix utilisateur invalides",
             strstr(erreursCapturees, "Choix invalide") != NULL);

    fclose(entree);
    fclose(sortie);
    fclose(erreur);

    entree = tmpfile();
    sortie = tmpfile();
    erreur = tmpfile();
    if (entree == NULL || sortie == NULL || erreur == NULL)
    {
        verifier("Creation des flux de consultation interactive", 0);
        if (entree != NULL)
            fclose(entree);
        if (sortie != NULL)
            fclose(sortie);
        if (erreur != NULL)
            fclose(erreur);
        return nbOK - okAvant;
    }

    preparationOK =
        fputs("1\nuser1\n1\ncle-menu\nalice@example.test\ncle-signature-user1\n"
              "2\n1\nuser1\n2\ncle-menu\nalice@example.test\ncle-signature-user1\n"
              "2\n1\nuser2\n3\ncle-signature\nbob@example.test\ncle-signature-user2\n"
              "2\n4\n1\n2\n1\n3\ncle-signature\n2\n"
              "4\nuser1\n5\ncle-menu\n1\n6\ncle-menu\n1\n0\n0\n",
             entree) >= 0 &&
        fflush(entree) == 0;
    rewind(entree);
    int consultationOK = preparationOK && bouclePhase5(entree, sortie, erreur);
    char sortieConsultation[16384];
    consultationOK = consultationOK &&
                     lireFlux(sortie, sortieConsultation, sizeof(sortieConsultation));
    verifier("Le sous-menu de consultation expose toutes les consultations",
             consultationOK &&
             strstr(sortieConsultation, "Consultation du registre Phase 5") != NULL &&
             strstr(sortieConsultation, "===== Bloc 0 =====") != NULL &&
             strstr(sortieConsultation, "===== Bloc 1 =====") != NULL &&
             strstr(sortieConsultation, "Proprietaire : user2") != NULL &&
             strstr(sortieConsultation, "Clefs de user1") != NULL &&
             strstr(sortieConsultation, "cle-menu") != NULL &&
             strstr(sortieConsultation, "Etat de la cle : REVOQUEE") != NULL &&
             strstr(sortieConsultation, "Date de creation :") != NULL);

    fclose(entree);
    fclose(sortie);
    fclose(erreur);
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
    int nbMerkle = testerArbresMerkle();
    int nbBlocs = testerCreationEtIntegriteBlocs();
    int nbComptes = testerComptesEtTokens();
    int nbEconomique = testerTraitementEconomique();
    int nbConsultation = testerFonctionsConsultation();
    int nbBoucle = testerBouclePhase5();

    int nbEchecs = nbTests - nbOK;
    int codeSortie = nbEchecs == 0 ? 0 : 1;
    printf("\nBILAN_PHASE phase=5 status=%s passed=%d failed=%d total=%d exit_code=%d\n",
           codeSortie == 0 ? "OK" : "ECHEC",
           nbOK, nbEchecs, nbTests, codeSortie);
    printf("  Blockchain : %d tests reussis\n", nbBlockchain);
    printf("  File : %d tests reussis\n", nbFile);
    printf("  Hashs et integrite : %d tests reussis\n", nbHashes);
    printf("  Arbres Merkle : %d tests reussis\n", nbMerkle);
    printf("  Minage et blocs : %d tests reussis\n", nbBlocs);
    printf("  Comptes et tokens : %d tests reussis\n", nbComptes);
    printf("  Traitement economique : %d tests reussis\n", nbEconomique);
    printf("  Fonctions de consultation : %d tests reussis\n", nbConsultation);
    printf("  Boucle Phase 5 : %d tests reussis\n", nbBoucle);
    return codeSortie;
}
