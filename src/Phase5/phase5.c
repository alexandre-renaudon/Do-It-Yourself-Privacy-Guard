#include "phase5.h"

#include <limits.h>

/// 1. Comptes utilisateurs et operations sur les tokens

static int trouverIndexCompte(const AccountRegistry *registry, const char *nom)
{
    if (registry == NULL || nom == NULL || registry->count != MAX_USERS + 1 ||
        strlen(nom) >= MAX_STRING)
        return -1;

    for (size_t i = 0; i < registry->count; i++)
    {
        if (memchr(registry->accounts[i].user, '\0', sizeof(registry->accounts[i].user)) == NULL)
            return -1;
        if (strcmp(registry->accounts[i].user, nom) == 0)
            return (int)i;
    }

    return -1;
}

/**
 * @brief Initialise les comptes prédéfinis des utilisateurs et de l'institution.
 * @param registry Registre de comptes à initialiser.
 * @return 1 en cas de succès, 0 si le pointeur est invalide.
 */
int initialiserComptes(AccountRegistry *registry)
{
    if (registry == NULL)
        return 0;

    memset(registry, 0, sizeof(*registry));

    for (size_t i = 0; i < MAX_USERS; i++)
    {
        int longueur = snprintf(registry->accounts[i].user,
                                sizeof(registry->accounts[i].user),
                                "user%zu", i + 1);
        if (longueur < 0 || (size_t)longueur >= sizeof(registry->accounts[i].user))
        {
            memset(registry, 0, sizeof(*registry));
            return 0;
        }
        registry->accounts[i].solde = PHASE5_INITIAL_USER_TOKENS;
    }

    size_t indexInstitution = MAX_USERS;
    int longueur = snprintf(registry->accounts[indexInstitution].user,
                            sizeof(registry->accounts[indexInstitution].user),
                            "%s", PHASE5_INSTITUTION_ACCOUNT);
    if (longueur < 0 || (size_t)longueur >= sizeof(registry->accounts[indexInstitution].user))
    {
        memset(registry, 0, sizeof(*registry));
        return 0;
    }

    registry->accounts[indexInstitution].solde = PHASE5_INITIAL_INSTITUTION_TOKENS;
    registry->count = MAX_USERS + 1;
    return 1;
}

/**
 * @brief Recherche un compte dans le registre.
 * @param registry Registre de comptes.
 * @param nom Nom exact du compte.
 * @return Pointeur vers le compte, ou NULL si le registre ou le nom est invalide.
 */
Account *trouverCompte(AccountRegistry *registry, const char *nom)
{
    int index = trouverIndexCompte(registry, nom);
    return index < 0 ? NULL : &registry->accounts[index];
}

/**
 * @brief Débite un montant positif si le compte en possède suffisamment.
 * @param registry Registre de comptes.
 * @param nom Nom du compte à débiter.
 * @param montant Nombre de tokens à débiter.
 * @return 1 si le débit est effectué, 0 sinon.
 */
int debiterTokens(AccountRegistry *registry, const char *nom, uint32_t montant)
{
    Account *compte = trouverCompte(registry, nom);
    if (compte == NULL || montant == 0 || compte->solde < montant)
        return 0;

    compte->solde -= montant;
    return 1;
}

/**
 * @brief Crédite un montant positif si le solde ne dépasse pas UINT32_MAX.
 * @param registry Registre de comptes.
 * @param nom Nom du compte à créditer.
 * @param montant Nombre de tokens à créditer.
 * @return 1 si le crédit est effectué, 0 sinon.
 */
int crediterTokens(AccountRegistry *registry, const char *nom, uint32_t montant)
{
    Account *compte = trouverCompte(registry, nom);
    if (compte == NULL || montant == 0 || UINT32_MAX - compte->solde < montant)
        return 0;

    compte->solde += montant;
    return 1;
}

/**
 * @brief Transfère atomiquement des tokens entre deux comptes.
 * @param registry Registre de comptes.
 * @param expediteur Compte débité.
 * @param destinataire Compte crédité.
 * @param montant Nombre positif de tokens à transférer.
 * @return 1 si le transfert est effectué, 0 en cas d'erreur ou de solde insuffisant.
 */
int transfererTokens(AccountRegistry *registry, const char *expediteur,
                     const char *destinataire, uint32_t montant)
{
    int indexExpediteur = trouverIndexCompte(registry, expediteur);
    int indexDestinataire = trouverIndexCompte(registry, destinataire);
    if (indexExpediteur < 0 || indexDestinataire < 0 || montant == 0)
        return 0;
    if (indexExpediteur == indexDestinataire)
        return 1;

    uint64_t soldeExpediteur = registry->accounts[indexExpediteur].solde;
    uint64_t soldeDestinataire = registry->accounts[indexDestinataire].solde;

    if (soldeExpediteur < montant)
        return 0;

    soldeExpediteur -= montant;
    soldeDestinataire += montant;
    if (soldeDestinataire > UINT32_MAX)
        return 0;

    registry->accounts[indexExpediteur].solde = (uint32_t)soldeExpediteur;
    registry->accounts[indexDestinataire].solde = (uint32_t)soldeDestinataire;
    return 1;
}

/**
 * @brief Règle atomiquement le coût d'une demande et la récompense du mineur.
 *
 * Le demandeur et le mineur doivent être des comptes utilisateur distincts
 * de l'institution. Ils peuvent être le même utilisateur.
 *
 * @param registry Registre de comptes.
 * @param demandeur Utilisateur qui paie la demande.
 * @param mineur Utilisateur récompensé.
 * @param cout Coût positif payé à l'institution.
 * @param recompense Récompense positive, strictement inférieure au coût.
 * @return 1 si le règlement est effectué, 0 sinon.
 */
int reglerTransactionTokens(AccountRegistry *registry, const char *demandeur,
                            const char *mineur, uint32_t cout, uint32_t recompense)
{
    int indexDemandeur = trouverIndexCompte(registry, demandeur);
    int indexMineur = trouverIndexCompte(registry, mineur);
    int indexInstitution = trouverIndexCompte(registry, PHASE5_INSTITUTION_ACCOUNT);

    if (indexDemandeur < 0 || indexMineur < 0 || indexInstitution < 0 ||
        indexDemandeur == indexInstitution || indexMineur == indexInstitution ||
        cout == 0 || recompense == 0 || recompense >= cout)
        return 0;

    uint64_t soldes[MAX_USERS + 1];
    for (size_t i = 0; i < registry->count; i++)
        soldes[i] = registry->accounts[i].solde;

    if (soldes[indexDemandeur] < cout)
        return 0;
    soldes[indexDemandeur] -= cout;
    soldes[indexInstitution] += cout;

    if (soldes[indexInstitution] < recompense)
        return 0;
    soldes[indexInstitution] -= recompense;
    soldes[indexMineur] += recompense;

    for (size_t i = 0; i < registry->count; i++)
    {
        if (soldes[i] > UINT32_MAX)
            return 0;
    }

    for (size_t i = 0; i < registry->count; i++)
        registry->accounts[i].solde = (uint32_t)soldes[i];

    return 1;
}

/// 2. Hachage des donnees et construction du bloc genesis

/**
 * @brief Calcule le SHA-256 d'un segment et l'écrit en hexadécimal.
 * @param donnees Octets à hacher.
 * @param longueur Nombre d'octets.
 * @param hashHex Tableau de sortie de taille HASHLENGTH.
 */
static void calculerHash(const BYTE *donnees, size_t longueur, BYTE hashHex[HASHLENGTH])
{
    static const char caracteresHex[] = "0123456789abcdef";
    uint8_t hash[SHA256_BLOCK_SIZE];
    SHA256_CTX contexte;

    sha256_init(&contexte);
    sha256_update(&contexte, donnees, longueur);
    sha256_final(&contexte, hash);

    for (size_t i = 0; i < SHA256_BLOCK_SIZE; i++)
    {
        hashHex[2 * i] = (BYTE)caracteresHex[hash[i] >> 4];
        hashHex[2 * i + 1] = (BYTE)caracteresHex[hash[i] & 0x0f];
    }
    hashHex[HASHLENGTH - 1] = '\0';
}

static int hashHexadecimalValide(const BYTE hash[HASHLENGTH])
{
    if (hash == NULL || memchr(hash, '\0', HASHLENGTH) == NULL ||
        strlen((const char *)hash) != HASHLENGTH - 1)
        return 0;

    for (size_t i = 0; i < HASHLENGTH - 1; i++)
    {
        BYTE caractere = hash[i];
        if (!((caractere >= '0' && caractere <= '9') ||
              (caractere >= 'a' && caractere <= 'f')))
            return 0;
    }

    return 1;
}

static size_t longueurBornee(const char *texte, size_t maximum)
{
    size_t longueur = 0;

    while (longueur < maximum && texte[longueur] != '\0')
        longueur++;

    return longueur;
}

static int ajouterChampTexte(char *tampon, size_t capacite, size_t *position,
                             const char *texte, size_t longueur)
{
    if (tampon == NULL || position == NULL || texte == NULL ||
        *position > capacite)
        return 0;

    int prefixe = snprintf(tampon + *position, capacite - *position, "%zu:", longueur);
    if (prefixe < 0 || (size_t)prefixe >= capacite - *position)
        return 0;

    *position += (size_t)prefixe;
    if (capacite - *position < longueur + 2)
        return 0;

    memcpy(tampon + *position, texte, longueur);
    *position += longueur;
    tampon[(*position)++] = ';';
    tampon[*position] = '\0';
    return 1;
}

static int ajouterChampNombre(char *tampon, size_t capacite, size_t *position,
                              long long valeur)
{
    char nombre[32];
    int longueur = snprintf(nombre, sizeof(nombre), "%lld", valeur);

    if (longueur < 0 || (size_t)longueur >= sizeof(nombre))
        return 0;

    return ajouterChampTexte(tampon, capacite, position, nombre, (size_t)longueur);
}

/**
 * @brief Alloue une copie d'une chaîne facultative.
 * @param texte Texte source, ou NULL.
 * @return Copie allouée, ou NULL si le texte est NULL ou si l'allocation échoue.
 */
static char *copierTexte(const char *texte)
{
    if (texte == NULL)
        return NULL;

    size_t longueur = strlen(texte) + 1;
    char *copie = malloc(longueur);

    if (copie != NULL)
        memcpy(copie, texte, longueur);

    return copie;
}

/**
 * @brief Calcule le hash SHA-256 hexadécimal du contenu d'un bloc.
 *
 * Le contenu est sérialisé de façon stable à partir de l'index, de la date,
 * du hash précédent, de la racine de Merkle et du nonce.
 *
 * @param bloc Bloc dont le hash doit être calculé.
 * @param hashHex Tableau de sortie de taille HASHLENGTH.
 * @return 1 si le hash a été calculé, 0 si les paramètres sont invalides.
 */
static int calculerHashBloc(const Block *bloc, BYTE hashHex[HASHLENGTH])
{
    char contenu[MAX_BUF];
    size_t position = 0;
    size_t longueurMineur;
    size_t longueurCommentaire;

    if (bloc == NULL || hashHex == NULL)
        return 0;

    if (!hashHexadecimalValide(bloc->previousHash) ||
        !hashHexadecimalValide(bloc->merkleTree))
        return 0;

    longueurMineur = longueurBornee(bloc->minerName, sizeof(bloc->minerName));
    longueurCommentaire = longueurBornee(bloc->comment, sizeof(bloc->comment));

    if (!ajouterChampNombre(contenu, sizeof(contenu), &position, bloc->index) ||
        !ajouterChampNombre(contenu, sizeof(contenu), &position, (long long)bloc->timestamp) ||
        !ajouterChampTexte(contenu, sizeof(contenu), &position,
                           (const char *)bloc->previousHash, HASHLENGTH - 1) ||
        !ajouterChampTexte(contenu, sizeof(contenu), &position,
                           (const char *)bloc->merkleTree, HASHLENGTH - 1) ||
        !ajouterChampNombre(contenu, sizeof(contenu), &position, bloc->nbTx) ||
        !ajouterChampTexte(contenu, sizeof(contenu), &position,
                           bloc->minerName, longueurMineur) ||
        !ajouterChampTexte(contenu, sizeof(contenu), &position,
                           bloc->comment, longueurCommentaire) ||
        !ajouterChampNombre(contenu, sizeof(contenu), &position, bloc->nonce))
        return 0;

    calculerHash((const BYTE *)contenu, position, hashHex);
    return 1;
}

/**
 * @brief Crée et insère le bloc genesis vide et non miné.
 *
 * Le hash de Merkle correspond au hash SHA-256 d'un contenu vide. Le hash
 * propre du genesis est calculé sans appliquer la difficulté de minage.
 *
 * @param blockchain Blockchain à initialiser.
 * @return 1 en cas de succès, 0 si la date ou une allocation échoue.
 */
static int ajouterBlocGenesis(Blockchain *blockchain)
{
    Block *genesis = calloc(1, sizeof(*genesis));
    Slist *noeud = malloc(sizeof(*noeud));

    if (genesis == NULL || noeud == NULL)
    {
        free(genesis);
        free(noeud);
        return 0;
    }

    genesis->timestamp = time(NULL);
    if (genesis->timestamp == (time_t)-1)
    {
        free(genesis);
        free(noeud);
        return 0;
    }

    genesis->index = 0;
    genesis->nbTx = 0;
    genesis->transactions = NULL;
    genesis->nonce = 0;
    memset(genesis->previousHash, '0', HASHLENGTH - 1);
    genesis->previousHash[HASHLENGTH - 1] = '\0';
    snprintf(genesis->minerName, sizeof(genesis->minerName), "%s", "Genesis");
    snprintf(genesis->comment, sizeof(genesis->comment), "%s", "Bloc genesis non mine");

    calculerHash((const BYTE *)"", 0, genesis->merkleTree);
    if (!calculerHashBloc(genesis, genesis->blockHash))
    {
        free(genesis);
        free(noeud);
        return 0;
    }

    noeud->info = genesis;
    noeud->next = NULL;
    blockchain->blocklist = noeud;
    blockchain->nbBlocks = 1;
    return 1;
}

/// 3. Initialisation de la blockchain et gestion des transactions FIFO

int initialiserBlockchain(Blockchain *blockchain, int difficulty)
{
    if (blockchain == NULL || difficulty < 0 || difficulty > SHA256_BLOCK_SIZE * 2)
        return 0;

    blockchain->difficulty = 0;
    blockchain->nbBlocks = 0;
    blockchain->blocklist = NULL;

    if (!ajouterBlocGenesis(blockchain))
        return 0;

    blockchain->difficulty = difficulty;
    return 1;
}

void detruireBlockchain(Blockchain *blockchain)
{
    if (blockchain == NULL)
        return;

    Slist *noeud = blockchain->blocklist;
    while (noeud != NULL)
    {
        Slist *suivant = noeud->next;
        Block *bloc = noeud->info;

        if (bloc != NULL)
        {
            Slist *transactionNoeud = bloc->transactions;
            while (transactionNoeud != NULL)
            {
                Slist *transactionSuivante = transactionNoeud->next;
                detruireTransaction(transactionNoeud->info);
                free(transactionNoeud);
                transactionNoeud = transactionSuivante;
            }

            free(bloc);
        }

        free(noeud);
        noeud = suivant;
    }

    blockchain->difficulty = 0;
    blockchain->nbBlocks = 0;
    blockchain->blocklist = NULL;
}

void initialiserFileTransactions(TransactionQueue *file)
{
    if (file == NULL)
        return;

    file->front = NULL;
    file->rear = NULL;
    file->size = 0;
}

void detruireTransaction(Transaction *transaction)
{
    if (transaction == NULL)
        return;

    free(transaction->typeTx);
    free(transaction->Key);
    free(transaction->Signature);
    free(transaction->issuerEmail);
    free(transaction->issuerPublicKeys);
    free(transaction);
}

int definirIdentiteEmetteur(Transaction *transaction, const char *courriel,
                            const char *clesPubliques)
{
    char *copieCourriel;
    char *copieClesPubliques;

    if (transaction == NULL || transaction->issuerEmail != NULL ||
        transaction->issuerPublicKeys != NULL ||
        courriel == NULL || courriel[0] == '\0' ||
        clesPubliques == NULL || clesPubliques[0] == '\0')
        return 0;

    copieCourriel = copierTexte(courriel);
    copieClesPubliques = copierTexte(clesPubliques);
    if (copieCourriel == NULL || copieClesPubliques == NULL)
    {
        free(copieCourriel);
        free(copieClesPubliques);
        return 0;
    }

    free(transaction->issuerEmail);
    free(transaction->issuerPublicKeys);
    transaction->issuerEmail = copieCourriel;
    transaction->issuerPublicKeys = copieClesPubliques;
    return 1;
}

int ajouterTransactionFile(TransactionQueue *file, const Transaction *transaction)
{
    if (file == NULL || transaction == NULL || file->size == SIZE_MAX)
        return 0;

    Transaction *copie = malloc(sizeof(*copie));
    if (copie == NULL)
        return 0;

    *copie = *transaction;
    copie->typeTx = copierTexte(transaction->typeTx);
    copie->Key = copierTexte(transaction->Key);
    copie->Signature = copierTexte(transaction->Signature);
    copie->issuerEmail = copierTexte(transaction->issuerEmail);
    copie->issuerPublicKeys = copierTexte(transaction->issuerPublicKeys);

    if ((transaction->typeTx != NULL && copie->typeTx == NULL) ||
        (transaction->Key != NULL && copie->Key == NULL) ||
        (transaction->Signature != NULL && copie->Signature == NULL) ||
        (transaction->issuerEmail != NULL && copie->issuerEmail == NULL) ||
        (transaction->issuerPublicKeys != NULL && copie->issuerPublicKeys == NULL))
    {
        detruireTransaction(copie);
        return 0;
    }

    Slist *noeud = malloc(sizeof(*noeud));
    if (noeud == NULL)
    {
        detruireTransaction(copie);
        return 0;
    }

    noeud->info = copie;
    noeud->next = NULL;

    if (file->rear == NULL)
        file->front = noeud;
    else
        file->rear->next = noeud;

    file->rear = noeud;
    file->size++;
    return 1;
}

Transaction *retirerTransactionFile(TransactionQueue *file)
{
    if (file == NULL || file->front == NULL)
        return NULL;

    Slist *noeud = file->front;
    Transaction *transaction = noeud->info;
    file->front = noeud->next;

    if (file->front == NULL)
        file->rear = NULL;

    free(noeud);
    file->size--;
    return transaction;
}

void detruireFileTransactions(TransactionQueue *file)
{
    if (file == NULL)
        return;

    Slist *noeud = file->front;
    while (noeud != NULL)
    {
        Slist *suivant = noeud->next;
        detruireTransaction(noeud->info);
        free(noeud);
        noeud = suivant;
    }

    initialiserFileTransactions(file);
}

/// 4. Validation, soumission et traitement des transactions en attente

static int transactionUtilisateurValide(AccountRegistry *registry,
                                        const Transaction *transaction)
{
    static const char *evenementsAcceptes[] = {"NCK", "RCK", "NSK", "RSK"};

    if (registry == NULL || transaction == NULL ||
        memchr(transaction->adSender, '\0', sizeof(transaction->adSender)) == NULL ||
        memchr(transaction->adReceiver, '\0', sizeof(transaction->adReceiver)) == NULL ||
        transaction->typeTx == NULL || transaction->Key == NULL ||
        transaction->Key[0] == '\0' ||
        strcmp((const char *)transaction->adReceiver, PHASE5_INSTITUTION_ACCOUNT) != 0 ||
        transaction->txAmount != PHASE5_TRANSACTION_COST)
        return 0;

    Account *demandeur = trouverCompte(registry, (const char *)transaction->adSender);
    if (demandeur == NULL ||
        strcmp(demandeur->user, PHASE5_INSTITUTION_ACCOUNT) == 0)
        return 0;

    for (size_t i = 0; i < sizeof(evenementsAcceptes) / sizeof(evenementsAcceptes[0]); i++)
    {
        if (strcmp(transaction->typeTx, evenementsAcceptes[i]) == 0)
            return 1;
    }

    return 0;
}

int soumettreTransaction(const Blockchain *blockchain, AccountRegistry *registry,
                         TransactionQueue *file,
                         const Transaction *transaction)
{
    if (blockchain == NULL || file == NULL ||
        !transactionUtilisateurValide(registry, transaction) ||
        !validerEvenementCle(blockchain, file, file->size, transaction))
        return 0;

    Account *demandeur = trouverCompte(registry, (const char *)transaction->adSender);
    Account *institution = trouverCompte(registry, PHASE5_INSTITUTION_ACCOUNT);
    if (demandeur == NULL || institution == NULL || PHASE5_TRANSACTION_COST == 0 ||
        demandeur->solde < PHASE5_TRANSACTION_COST ||
        UINT32_MAX - institution->solde < PHASE5_TRANSACTION_COST)
        return 0;

    if (!transfererTokens(registry, demandeur->user, PHASE5_INSTITUTION_ACCOUNT,
                          PHASE5_TRANSACTION_COST))
        return 0;

    if (!ajouterTransactionFile(file, transaction))
    {
        if (!transfererTokens(registry, PHASE5_INSTITUTION_ACCOUNT,
                              demandeur->user, PHASE5_TRANSACTION_COST))
            fprintf(stderr, "Erreur: impossible d'annuler le debit apres echec de mise en file.\n");
        return 0;
    }

    return 1;
}

int traiterTransactionsEnAttente(Blockchain *blockchain, TransactionQueue *file,
                                 AccountRegistry *registry)
{
    if (blockchain == NULL || file == NULL || registry == NULL ||
        file->front == NULL || file->size == 0 ||
        registry->count != MAX_USERS + 1)
        return 0;

    size_t nombre = file->size < (size_t)MAXTX ? file->size : (size_t)MAXTX;
    Slist *noeud = file->front;
    for (size_t i = 0; i < nombre; i++)
    {
        if (noeud == NULL ||
            !transactionUtilisateurValide(registry, noeud->info) ||
            !validerEvenementCle(blockchain, file, i, noeud->info))
            return 0;
        noeud = noeud->next;
    }

    Account *institution = trouverCompte(registry, PHASE5_INSTITUTION_ACCOUNT);
    if (institution == NULL || PHASE5_MINER_REWARD == 0 ||
        PHASE5_MINER_REWARD >= PHASE5_TRANSACTION_COST ||
        institution->solde < PHASE5_MINER_REWARD)
        return 0;

    char mineursEligibles[MAX_USERS][MAX_STRING];
    size_t nombreMineursEligibles = 0;
    for (size_t i = 0; i < MAX_USERS; i++)
    {
        char nom[MAX_STRING];
        int longueur = snprintf(nom, sizeof(nom), "user%zu", i + 1);
        if (longueur < 0 || (size_t)longueur >= sizeof(nom))
            return 0;

        Account *compte = trouverCompte(registry, nom);
        if (compte != NULL &&
            UINT32_MAX - compte->solde >= PHASE5_MINER_REWARD)
            snprintf(mineursEligibles[nombreMineursEligibles++],
                     sizeof(mineursEligibles[0]), "%s", nom);
    }

    if (nombreMineursEligibles == 0)
        return 0;

    static int aleatoireInitialise = 0;
    if (!aleatoireInitialise)
    {
        time_t maintenant = time(NULL);
        if (maintenant != (time_t)-1)
            srand((unsigned int)maintenant);
        aleatoireInitialise = 1;
    }

    const char *mineur = mineursEligibles[(size_t)rand() % nombreMineursEligibles];
    if (!transfererTokens(registry, PHASE5_INSTITUTION_ACCOUNT, mineur,
                          PHASE5_MINER_REWARD))
        return 0;

    if (!creerEtAjouterBloc(blockchain, file, mineur))
    {
        if (!transfererTokens(registry, mineur, PHASE5_INSTITUTION_ACCOUNT,
                              PHASE5_MINER_REWARD))
            fprintf(stderr, "Erreur: impossible d'annuler la recompense apres echec du minage.\n");
        return 0;
    }

    return 1;
}

/// 5. Hash des transactions, arbre de Merkle et minage

static int calculerTxid(const Transaction *transaction, BYTE txid[HASHLENGTH])
{
    if (transaction == NULL || txid == NULL)
        return 0;

    const char *expediteur = (const char *)transaction->adSender;
    const char *destinataire = (const char *)transaction->adReceiver;
    const char *type = (transaction->typeTx != NULL) ? transaction->typeTx : "";
    const char *cle = (transaction->Key != NULL) ? transaction->Key : "";
    const char *signature = (transaction->Signature != NULL) ? transaction->Signature : "";
    const char *courrielEmetteur = (transaction->issuerEmail != NULL) ? transaction->issuerEmail : "";
    const char *clesPubliquesEmetteur =
        (transaction->issuerPublicKeys != NULL) ? transaction->issuerPublicKeys : "";

    size_t lExpediteur = longueurBornee(expediteur, HASHLENGTH - 1);
    size_t lDestinataire = longueurBornee(destinataire, HASHLENGTH - 1);
    size_t lType = strlen(type);
    size_t lCle = strlen(cle);
    size_t lSignature = strlen(signature);
    size_t lCourrielEmetteur = strlen(courrielEmetteur);
    size_t lClesPubliquesEmetteur = strlen(clesPubliquesEmetteur);
    size_t lCommentaire = longueurBornee(transaction->comment, MAX_STRING - 1);

    int identitePresente = transaction->issuerEmail != NULL ||
                           transaction->issuerPublicKeys != NULL;
    size_t capacite = lExpediteur + lDestinataire + lType + lCle + lSignature +
                      (identitePresente ? lCourrielEmetteur + lClesPubliquesEmetteur + 64 : 0) +
                      lCommentaire + 256;
    char *contenu = malloc(capacite);
    size_t position = 0;
    BYTE premierHash[SHA256_BLOCK_SIZE];
    BYTE secondHash[SHA256_BLOCK_SIZE];

    if (contenu == NULL)
        return 0;

    if (!ajouterChampNombre(contenu, capacite, &position, (long long)transaction->timestamp) ||
        !ajouterChampTexte(contenu, capacite, &position, expediteur, lExpediteur) ||
        !ajouterChampTexte(contenu, capacite, &position, destinataire, lDestinataire) ||
        !ajouterChampNombre(contenu, capacite, &position, (long long)transaction->txAmount) ||
        !ajouterChampTexte(contenu, capacite, &position, type, lType) ||
        !ajouterChampTexte(contenu, capacite, &position, cle, lCle) ||
        !ajouterChampTexte(contenu, capacite, &position, signature, lSignature) ||
        (identitePresente &&
         (!ajouterChampTexte(contenu, capacite, &position, courrielEmetteur, lCourrielEmetteur) ||
          !ajouterChampTexte(contenu, capacite, &position, clesPubliquesEmetteur, lClesPubliquesEmetteur))) ||
        !ajouterChampTexte(contenu, capacite, &position, transaction->comment, lCommentaire))
    {
        free(contenu);
        return 0;
    }

    SHA256_CTX contexte;
    sha256_init(&contexte);
    sha256_update(&contexte, (const BYTE *)contenu, position);
    sha256_final(&contexte, premierHash);
    free(contenu);

    sha256_init(&contexte);
    sha256_update(&contexte, premierHash, sizeof(premierHash));
    sha256_final(&contexte, secondHash);
    static const char caracteresHex[] = "0123456789abcdef";
    for (size_t i = 0; i < SHA256_BLOCK_SIZE; i++)
    {
        txid[2 * i] = (BYTE)caracteresHex[secondHash[i] >> 4];
        txid[2 * i + 1] = (BYTE)caracteresHex[secondHash[i] & 0x0f];
    }
    txid[HASHLENGTH - 1] = '\0';

    return 1;
}

int calculerHashTransaction(Transaction *transaction)
{
    if (transaction == NULL)
        return 0;

    return calculerTxid(transaction, transaction->txid);
}

int calculerRacineMerkle(const Slist *transactions, int nbTx, BYTE racine[HASHLENGTH])
{
    if (racine == NULL || nbTx < 0)
        return 0;

    if (nbTx == 0)
    {
        if (transactions != NULL)
            return 0;

        calculerHash((const BYTE *)"", 0, racine);
        return 1;
    }

    BYTE (*niveau)[HASHLENGTH] = malloc(((size_t)nbTx + 1) * sizeof(*niveau));
    if (niveau == NULL)
        return 0;

    int nbNoeuds = 0;
    const Slist *noeud = transactions;

    while (noeud != NULL && nbNoeuds < nbTx)
    {
        if (noeud->info == NULL || !calculerTxid(noeud->info, niveau[nbNoeuds]))
        {
            free(niveau);
            return 0;
        }

        nbNoeuds++;
        noeud = noeud->next;
    }

    if (nbNoeuds != nbTx || noeud != NULL)
    {
        free(niveau);
        return 0;
    }

    int taille = nbTx;
    while (taille > 1)
    {
        if (taille % 2 != 0)
        {
            memcpy(niveau[taille], niveau[taille - 1], HASHLENGTH);
            taille++;
        }

        int suivant = 0;
        for (int i = 0; i < taille; i += 2)
        {
            BYTE paire[2 * (HASHLENGTH - 1)];

            memcpy(paire, niveau[i], HASHLENGTH - 1);
            memcpy(paire + (HASHLENGTH - 1), niveau[i + 1], HASHLENGTH - 1);
            calculerHash(paire, sizeof(paire), niveau[suivant++]);
        }

        taille = suivant;
    }

    memcpy(racine, niveau[0], HASHLENGTH);
    free(niveau);
    return 1;
}

static int hashRespecteDifficulte(const BYTE hash[HASHLENGTH], int difficulte)
{
    if (difficulte < 0 || difficulte > SHA256_BLOCK_SIZE * 2)
        return 0;

    for (int i = 0; i < difficulte; i++)
    {
        if (hash[i] != '0')
            return 0;
    }

    return 1;
}

int minerBloc(Block *bloc, int difficulte)
{
    BYTE hash[HASHLENGTH];

    if (bloc == NULL || difficulte < 0 || difficulte > SHA256_BLOCK_SIZE * 2)
        return 0;

    bloc->nonce = 0;

    while (1)
    {
        if (!calculerHashBloc(bloc, hash))
            return 0;

        if (hashRespecteDifficulte(hash, difficulte))
            break;

        if (bloc->nonce == LONG_MAX)
            return 0;

        bloc->nonce++;
    }

    memcpy(bloc->blockHash, hash, HASHLENGTH);
    return 1;
}

int creerEtAjouterBloc(Blockchain *blockchain, TransactionQueue *file, const char *nomMineur)
{
    if (blockchain == NULL || file == NULL || nomMineur == NULL ||
        blockchain->blocklist == NULL || file->front == NULL || file->size == 0)
        return 0;

    Slist *dernierNoeud = blockchain->blocklist;
    while (dernierNoeud->next != NULL)
        dernierNoeud = dernierNoeud->next;

    const Block *dernier = dernierNoeud->info;
    if (dernier == NULL)
        return 0;

    size_t nombre = (file->size < (size_t)MAXTX) ? file->size : (size_t)MAXTX;
    Slist *debut = file->front;
    Slist *fin = debut;

    for (size_t i = 1; i < nombre; i++)
    {
        fin = fin->next;
        if (fin == NULL)
            return 0;
    }

    Block *bloc = calloc(1, sizeof(*bloc));
    Slist *noeudBloc = malloc(sizeof(*noeudBloc));
    time_t maintenant = time(NULL);

    if (bloc == NULL || noeudBloc == NULL || maintenant == (time_t)-1)
    {
        free(bloc);
        free(noeudBloc);
        return 0;
    }

    Slist *reste = fin->next;
    fin->next = NULL;
    file->front = reste;
    if (reste == NULL)
        file->rear = NULL;
    file->size -= nombre;

    int succes = 1;
    for (Slist *noeud = debut; noeud != NULL; noeud = noeud->next)
    {
        if (noeud->info == NULL || !calculerHashTransaction(noeud->info))
        {
            succes = 0;
            break;
        }
    }

    if (succes)
    {
        bloc->index = dernier->index + 1;
        bloc->timestamp = maintenant;
        memcpy(bloc->previousHash, dernier->blockHash, HASHLENGTH);
        bloc->nbTx = (int)nombre;
        bloc->transactions = debut;
        snprintf(bloc->minerName, sizeof(bloc->minerName), "%s", nomMineur);
        snprintf(bloc->comment, sizeof(bloc->comment), "%s", "Bloc mine");
        bloc->nonce = 0;

        succes = calculerRacineMerkle(debut, bloc->nbTx, bloc->merkleTree) &&
                 minerBloc(bloc, blockchain->difficulty);
    }

    if (!succes)
    {
        fin->next = file->front;
        file->front = debut;
        if (file->rear == NULL)
            file->rear = fin;
        file->size += nombre;

        free(bloc);
        free(noeudBloc);
        return 0;
    }

    noeudBloc->info = bloc;
    noeudBloc->next = NULL;
    dernierNoeud->next = noeudBloc;
    blockchain->nbBlocks++;
    return 1;
}

/// 6. Verification des blocs et integrite de la blockchain

static int verifierBloc(const Block *bloc, const Block *precedent, int position, int difficulte)
{
    BYTE hash[HASHLENGTH];
    BYTE racine[HASHLENGTH];
    int nombre = 0;

    if (bloc->index != position)
    {
        fprintf(stderr, "Bloc %d invalide : index %d au lieu de %d.\n", position, bloc->index, position);
        return 0;
    }

    for (const Slist *noeud = bloc->transactions; noeud != NULL; noeud = noeud->next)
    {
        const Transaction *transaction = noeud->info;

        if (transaction == NULL || !calculerTxid(transaction, hash) ||
            memcmp(hash, transaction->txid, HASHLENGTH - 1) != 0)
        {
            fprintf(stderr, "Bloc %d invalide : le txid de la transaction %d ne correspond pas a son contenu.\n",
                    position, nombre);
            return 0;
        }

        nombre++;
        if (nombre > MAXTX)
            break;
    }

    if (bloc->nbTx < 0 || bloc->nbTx > MAXTX || nombre != bloc->nbTx)
    {
        fprintf(stderr, "Bloc %d invalide : le nombre de transactions ne correspond pas a la liste.\n", position);
        return 0;
    }

    if (!calculerRacineMerkle(bloc->transactions, bloc->nbTx, racine) ||
        memcmp(racine, bloc->merkleTree, HASHLENGTH - 1) != 0)
    {
        fprintf(stderr, "Bloc %d invalide : la racine de Merkle ne correspond pas aux transactions.\n", position);
        return 0;
    }

    if (!calculerHashBloc(bloc, hash) || memcmp(hash, bloc->blockHash, HASHLENGTH - 1) != 0)
    {
        fprintf(stderr, "Bloc %d invalide : le hash du bloc ne correspond pas a son contenu.\n", position);
        return 0;
    }

    if (position == 0)
    {
        if (strlen((const char *)bloc->previousHash) != HASHLENGTH - 1 ||
            strspn((const char *)bloc->previousHash, "0") != HASHLENGTH - 1 ||
            bloc->nbTx != 0 || bloc->transactions != NULL || bloc->nonce != 0)
        {
            fprintf(stderr, "Genesis invalide : hash precedent nul, aucune transaction et nonce a zero attendus.\n");
            return 0;
        }

        return 1;
    }

    if (memcmp(bloc->previousHash, precedent->blockHash, HASHLENGTH - 1) != 0)
    {
        fprintf(stderr, "Bloc %d invalide : le chainage avec le bloc %d est rompu.\n", position, position - 1);
        return 0;
    }

    if (!hashRespecteDifficulte(bloc->blockHash, difficulte))
    {
        fprintf(stderr, "Bloc %d invalide : le hash ne respecte pas la difficulte (%d zeros).\n", position, difficulte);
        return 0;
    }

    return 1;
}

int verifierIntegriteBlockchain(const Blockchain *blockchain)
{
    if (blockchain == NULL ||
        blockchain->difficulty < 0 ||
        blockchain->difficulty > SHA256_BLOCK_SIZE * 2 ||
        blockchain->blocklist == NULL ||
        blockchain->nbBlocks <= 0)
    {
        fprintf(stderr, "Blockchain invalide : difficulte ou genesis invalide.\n");
        return 0;
    }

    const Block *precedent = NULL;
    int position = 0;

    for (const Slist *noeud = blockchain->blocklist; noeud != NULL; noeud = noeud->next)
    {
        const Block *bloc = noeud->info;

        if (bloc == NULL)
        {
            fprintf(stderr, "Blockchain invalide : le bloc %d est vide.\n", position);
            return 0;
        }

        if (!verifierBloc(bloc, precedent, position, blockchain->difficulty))
            return 0;

        precedent = bloc;
        position++;
    }

    if (position != blockchain->nbBlocks)
    {
        fprintf(stderr, "Blockchain invalide : %d bloc(s) lies mais nbBlocks vaut %d.\n",
                position, blockchain->nbBlocks);
        return 0;
    }

    return 1;
}

/// 7. Rejeu et validation des evenements de cles

typedef struct
{
    int existe;
    int revoquee;
    int blocDeclaration;
    time_t dateCreation;
    char proprietaire[HASHLENGTH];
} EtatCle;

static int codeEvenementCle(const char *typeTx)
{
    if (typeTx == NULL)
        return 0;
    if (strcmp(typeTx, "NCK") == 0)
        return 1;
    if (strcmp(typeTx, "RCK") == 0)
        return 2;
    if (strcmp(typeTx, "NSK") == 0)
        return 3;
    if (strcmp(typeTx, "RSK") == 0)
        return 4;
    return 0;
}

static int evenementEstDeclarationCle(int code)
{
    return code == 1 || code == 3;
}

static int evenementEstRevocationCle(int code)
{
    return code == 2 || code == 4;
}

static int familleEvenementCle(int code)
{
    return (code == 1 || code == 2) ? 0 : 1;
}

static int familleTypeCreation(const char *typeCreation)
{
    if (typeCreation == NULL)
        return -1;
    if (strcmp(typeCreation, "NCK") == 0)
        return 0;
    if (strcmp(typeCreation, "NSK") == 0)
        return 1;
    return -1;
}

static int evenementCleValide(const EtatCle *etat, int code, const char *expediteur)
{
    int memeProprietaire = etat->existe &&
                           strncmp(etat->proprietaire, expediteur, HASHLENGTH - 1) == 0;

    if (evenementEstDeclarationCle(code))
        return !etat->existe || memeProprietaire;
    if (evenementEstRevocationCle(code))
        return memeProprietaire && !etat->revoquee;
    return 0;
}

static void appliquerEvenementCle(EtatCle *etat, int code, const char *expediteur,
                                  int numeroBloc, time_t dateCreation)
{
    if (evenementEstDeclarationCle(code))
    {
        etat->existe = 1;
        etat->revoquee = 0;
        etat->blocDeclaration = numeroBloc;
        etat->dateCreation = dateCreation;
        snprintf(etat->proprietaire, sizeof(etat->proprietaire), "%.*s", HASHLENGTH - 1, expediteur);
    }
    else
    {
        etat->revoquee = 1;
    }
}

static void rejouerEvenementsCle(const Blockchain *blockchain, const char *cle, int famille, EtatCle *etat)
{
    memset(etat, 0, sizeof(*etat));
    etat->blocDeclaration = -1;

    if (blockchain == NULL)
        return;

    for (const Slist *noeudBloc = blockchain->blocklist; noeudBloc != NULL; noeudBloc = noeudBloc->next)
    {
        const Block *bloc = noeudBloc->info;

        if (bloc == NULL)
            continue;

        for (const Slist *noeud = bloc->transactions; noeud != NULL; noeud = noeud->next)
        {
            const Transaction *transaction = noeud->info;
            int code = (transaction != NULL) ? codeEvenementCle(transaction->typeTx) : 0;

            if (code == 0 || familleEvenementCle(code) != famille ||
                transaction->Key == NULL || strcmp(transaction->Key, cle) != 0)
                continue;

            if (evenementCleValide(etat, code, (const char *)transaction->adSender))
                appliquerEvenementCle(etat, code, (const char *)transaction->adSender,
                                      bloc->index, transaction->timestamp);
        }
    }
}

static const Transaction *premiereDeclarationCle(const Blockchain *blockchain, const char *cle, int famille)
{
    for (const Slist *noeudBloc = blockchain->blocklist; noeudBloc != NULL; noeudBloc = noeudBloc->next)
    {
        const Block *bloc = noeudBloc->info;

        if (bloc == NULL)
            continue;

        for (const Slist *noeud = bloc->transactions; noeud != NULL; noeud = noeud->next)
        {
            const Transaction *transaction = noeud->info;
            int code = (transaction != NULL) ? codeEvenementCle(transaction->typeTx) : 0;

            if (evenementEstDeclarationCle(code) && familleEvenementCle(code) == famille &&
                transaction->Key != NULL && strcmp(transaction->Key, cle) == 0)
                return transaction;
        }
    }

    return NULL;
}

/// 8. Affichage du registre et consultations des cles

static const char *libelleEvenementCle(int code)
{
    switch (code)
    {
    case 1:
        return "diffusion d'une clef de chiffrement";
    case 2:
        return "revocation d'une clef de chiffrement";
    case 3:
        return "creation d'une clef de verification de signature";
    case 4:
        return "revocation d'une clef de verification de signature";
    default:
        return "evenement inconnu";
    }
}

static void ecrireDateBlockchain(FILE *sortie, time_t date)
{
    char tampon[32];
    struct tm *temps = gmtime(&date);

    if (temps != NULL && strftime(tampon, sizeof(tampon), "%Y-%m-%d %H:%M:%S", temps) > 0)
        fprintf(sortie, "%s UTC", tampon);
    else
        fprintf(sortie, "%lld", (long long)date);
}

int afficherIdentiteEmetteur(const Transaction *transaction, FILE *sortie)
{
    if (transaction == NULL || sortie == NULL ||
        transaction->issuerEmail == NULL || transaction->issuerEmail[0] == '\0' ||
        transaction->issuerPublicKeys == NULL || transaction->issuerPublicKeys[0] == '\0')
        return 0;

    if (fprintf(sortie, "    Courriel emetteur       : %s\n"
                        "    Cles publiques emetteur : %s\n",
                transaction->issuerEmail, transaction->issuerPublicKeys) < 0)
        return 0;

    return 1;
}

static void ecrireTransactionBlockchain(FILE *sortie, const Transaction *transaction, int position)
{
    int code = codeEvenementCle(transaction->typeTx);

    fprintf(sortie, "  Transaction %d\n", position);
    fprintf(sortie, "    txid        : %.*s\n", HASHLENGTH - 1, (const char *)transaction->txid);
    fprintf(sortie, "    Date        : ");
    ecrireDateBlockchain(sortie, transaction->timestamp);
    fprintf(sortie, "\n");
    fprintf(sortie, "    De          : %.*s\n", HASHLENGTH - 1, (const char *)transaction->adSender);
    fprintf(sortie, "    Vers        : %.*s\n", HASHLENGTH - 1, (const char *)transaction->adReceiver);
    fprintf(sortie, "    Montant     : %ld token(s)\n", transaction->txAmount);

    if (code != 0)
        fprintf(sortie, "    Evenement   : %s (%s)\n", transaction->typeTx, libelleEvenementCle(code));
    else
        fprintf(sortie, "    Evenement   : %s\n", transaction->typeTx != NULL ? transaction->typeTx : "-");

    fprintf(sortie, "    Clef        : %s\n", transaction->Key != NULL ? transaction->Key : "-");
    fprintf(sortie, "    Signature   : %s\n", transaction->Signature != NULL ? transaction->Signature : "-");
    if (transaction->issuerEmail != NULL && transaction->issuerPublicKeys != NULL)
        afficherIdentiteEmetteur(transaction, sortie);
    fprintf(sortie, "    Commentaire : %.*s\n", MAX_STRING - 1, transaction->comment);
}

static void ecrireBlocBlockchain(FILE *sortie, const Block *bloc)
{
    int position = 1;

    fprintf(sortie, "===== Bloc %d =====\n", bloc->index);
    fprintf(sortie, "Date           : ");
    ecrireDateBlockchain(sortie, bloc->timestamp);
    fprintf(sortie, "\n");
    fprintf(sortie, "Mineur         : %.*s\n", MAX_STRING - 1, bloc->minerName);
    fprintf(sortie, "Commentaire    : %.*s\n", MAX_STRING - 1, bloc->comment);
    fprintf(sortie, "Nonce          : %ld\n", bloc->nonce);
    fprintf(sortie, "Hash precedent : %.*s\n", HASHLENGTH - 1, (const char *)bloc->previousHash);
    fprintf(sortie, "Racine Merkle  : %.*s\n", HASHLENGTH - 1, (const char *)bloc->merkleTree);
    fprintf(sortie, "Hash du bloc   : %.*s\n", HASHLENGTH - 1, (const char *)bloc->blockHash);
    fprintf(sortie, "Transactions   : %d\n", bloc->nbTx);

    for (const Slist *noeud = bloc->transactions; noeud != NULL; noeud = noeud->next)
    {
        if (noeud->info != NULL)
            ecrireTransactionBlockchain(sortie, noeud->info, position);
        position++;
    }
}

int afficherBlockchain(const Blockchain *blockchain, FILE *sortie)
{
    if (blockchain == NULL || sortie == NULL || blockchain->blocklist == NULL)
        return 0;

    fprintf(sortie, "Blockchain : %d bloc(s), difficulte %d\n\n", blockchain->nbBlocks, blockchain->difficulty);

    for (const Slist *noeud = blockchain->blocklist; noeud != NULL; noeud = noeud->next)
    {
        if (noeud->info == NULL)
            continue;

        ecrireBlocBlockchain(sortie, noeud->info);
        fprintf(sortie, "\n");
    }

    return 1;
}

int afficherBloc(const Blockchain *blockchain, int numero, FILE *sortie)
{
    if (blockchain == NULL || sortie == NULL)
        return 0;

    for (const Slist *noeud = blockchain->blocklist; noeud != NULL; noeud = noeud->next)
    {
        const Block *bloc = noeud->info;

        if (bloc != NULL && bloc->index == numero)
        {
            ecrireBlocBlockchain(sortie, bloc);
            return 1;
        }
    }

    return 0;
}

int rechercherProprietaireCle(const Blockchain *blockchain, const char *cle,
                              const char *typeCreation, char proprietaire[HASHLENGTH])
{
    EtatCle etat;
    int famille = familleTypeCreation(typeCreation);

    if (proprietaire == NULL)
        return 0;

    proprietaire[0] = '\0';

    if (blockchain == NULL || cle == NULL || cle[0] == '\0' || famille < 0)
        return 0;

    rejouerEvenementsCle(blockchain, cle, famille, &etat);
    if (!etat.existe || etat.revoquee)
        return 0;

    memcpy(proprietaire, etat.proprietaire, HASHLENGTH);
    return 1;
}

int afficherClesUtilisateur(const Blockchain *blockchain, const char *utilisateur, FILE *sortie)
{
    int nbCles = 0;

    if (blockchain == NULL || utilisateur == NULL || utilisateur[0] == '\0' || sortie == NULL)
        return 0;

    for (const Slist *noeudBloc = blockchain->blocklist; noeudBloc != NULL; noeudBloc = noeudBloc->next)
    {
        const Block *bloc = noeudBloc->info;

        if (bloc == NULL)
            continue;

        for (const Slist *noeud = bloc->transactions; noeud != NULL; noeud = noeud->next)
        {
            const Transaction *transaction = noeud->info;
            int code = (transaction != NULL) ? codeEvenementCle(transaction->typeTx) : 0;
            EtatCle etat;
            int famille;

            if (!evenementEstDeclarationCle(code) || transaction->Key == NULL || transaction->Key[0] == '\0')
                continue;

            famille = familleEvenementCle(code);
            if (premiereDeclarationCle(blockchain, transaction->Key, famille) != transaction)
                continue;

            rejouerEvenementsCle(blockchain, transaction->Key, famille, &etat);
            if (!etat.existe || strncmp(etat.proprietaire, utilisateur, HASHLENGTH - 1) != 0)
                continue;

            if (nbCles == 0)
                fprintf(sortie, "Clefs de %s :\n", utilisateur);

            fprintf(sortie, "  - %s | %s | %s | bloc %d | %s\n", transaction->Key,
                    famille == 0 ? "NCK" : "NSK", famille == 0 ? "chiffrement" : "signature",
                    etat.blocDeclaration, etat.revoquee ? "REVOQUEE" : "VALIDE");
            nbCles++;
        }
    }

    if (nbCles == 0)
        fprintf(sortie, "Aucune clef declaree par %s.\n", utilisateur);

    return 1;
}

int cleEstRevoquee(const Blockchain *blockchain, const char *cle, const char *typeCreation, int *revoquee)
{
    EtatCle etat;
    int famille = familleTypeCreation(typeCreation);

    if (revoquee == NULL)
        return 0;

    *revoquee = 0;

    if (blockchain == NULL || cle == NULL || cle[0] == '\0' || famille < 0)
        return 0;

    rejouerEvenementsCle(blockchain, cle, famille, &etat);
    if (!etat.existe)
        return 0;

    *revoquee = etat.revoquee;
    return 1;
}

int obtenirDateCreationCle(const Blockchain *blockchain, const char *cle,
                           const char *typeCreation, time_t *dateCreation)
{
    EtatCle etat;
    int famille = familleTypeCreation(typeCreation);

    if (dateCreation == NULL)
        return 0;

    *dateCreation = (time_t)0;
    if (blockchain == NULL || cle == NULL || cle[0] == '\0' || famille < 0)
        return 0;

    rejouerEvenementsCle(blockchain, cle, famille, &etat);
    if (!etat.existe)
        return 0;

    *dateCreation = etat.dateCreation;
    return 1;
}

int validerEvenementCle(const Blockchain *blockchain, const TransactionQueue *file,
                        size_t nombrePrecedentes, const Transaction *transaction)
{
    EtatCle etat;
    int code;
    int famille;
    const Slist *noeud;

    if (blockchain == NULL || file == NULL || transaction == NULL)
        return 0;

    code = codeEvenementCle(transaction->typeTx);
    if (code == 0 || transaction->Key == NULL || transaction->Key[0] == '\0' ||
        memchr(transaction->adSender, '\0', sizeof(transaction->adSender)) == NULL ||
        transaction->adSender[0] == '\0' || nombrePrecedentes > file->size)
        return 0;

    famille = familleEvenementCle(code);
    rejouerEvenementsCle(blockchain, transaction->Key, famille, &etat);

    noeud = file->front;
    for (size_t i = 0; i < nombrePrecedentes; i++)
    {
        if (noeud == NULL || noeud->info == NULL)
            return 0;

        const Transaction *precedente = noeud->info;
        int codePrecedent = codeEvenementCle(precedente->typeTx);
        if (codePrecedent != 0 &&
            familleEvenementCle(codePrecedent) == famille &&
            precedente->Key != NULL &&
            strcmp(precedente->Key, transaction->Key) == 0)
        {
            if (memchr(precedente->adSender, '\0', sizeof(precedente->adSender)) == NULL ||
                precedente->adSender[0] == '\0' ||
                !evenementCleValide(&etat, codePrecedent,
                                    (const char *)precedente->adSender))
                return 0;
            appliquerEvenementCle(&etat, codePrecedent,
                                  (const char *)precedente->adSender, -1,
                                  precedente->timestamp);
        }

        noeud = noeud->next;
    }

    return evenementCleValide(&etat, code, (const char *)transaction->adSender);
}

/// 9. Saisie et menus interactifs de la phase 5

static int lireLigne(FILE *entree, FILE *erreur, char *tampon, size_t capacite)
{
    if (fgets(tampon, (int)capacite, entree) == NULL)
    {
        if (ferror(entree))
            fprintf(erreur, "Erreur de lecture de l'entree utilisateur.\n");
        return 0;
    }

    size_t longueur = strlen(tampon);
    if (longueur > 0 && tampon[longueur - 1] == '\n')
    {
        tampon[--longueur] = '\0';
    }
    else if (!feof(entree))
    {
        int caractere;
        while ((caractere = fgetc(entree)) != '\n' && caractere != EOF)
            ;
        fprintf(erreur, "Entree trop longue (maximum %zu caracteres).\n", capacite - 1);
        return -1;
    }

    if (longueur > 0 && tampon[longueur - 1] == '\r')
        tampon[longueur - 1] = '\0';

    return 1;
}

static int creerDemandeDepuisEntree(const Blockchain *blockchain,
                                    AccountRegistry *registry, TransactionQueue *file,
                                    FILE *entree, FILE *sortie, FILE *erreur)
{
    static const char *evenements[] = {"NCK", "RCK", "NSK", "RSK"};
    char nomUtilisateur[MAX_STRING];
    char choixEvenement[16];
    char cle[MAX_BUF];
    char courriel[MAX_BUF];
    char clesPubliques[MAX_BUF];

    fprintf(sortie, "Utilisateur demandeur (user1..user%u) : ", (unsigned int)MAX_USERS);
    int resultatLecture = lireLigne(entree, erreur, nomUtilisateur, sizeof(nomUtilisateur));
    if (resultatLecture == 0)
        return 0;
    if (resultatLecture < 0)
        return 1;

    fprintf(sortie, "Evenement : 1=NCK (declarer cle), 2=RCK (revoquer cle), "
                    "3=NSK (declarer cle de signature), 4=RSK (revoquer cle de signature) : ");
    resultatLecture = lireLigne(entree, erreur, choixEvenement, sizeof(choixEvenement));
    if (resultatLecture == 0)
        return 0;
    if (resultatLecture < 0)
        return 1;
    if (choixEvenement[0] < '1' || choixEvenement[0] > '4' ||
        choixEvenement[1] != '\0')
    {
        fprintf(erreur, "Evenement invalide; choisissez une valeur de 1 a 4.\n");
        return 1;
    }

    fprintf(sortie, "Cle publique (texte ou representation hexadecimale) : ");
    resultatLecture = lireLigne(entree, erreur, cle, sizeof(cle));
    if (resultatLecture == 0)
        return 0;
    if (resultatLecture < 0)
        return 1;
    if (cle[0] == '\0')
    {
        fprintf(erreur, "La cle ne peut pas etre vide.\n");
        return 1;
    }

    fprintf(sortie, "Courriel de l'emetteur : ");
    resultatLecture = lireLigne(entree, erreur, courriel, sizeof(courriel));
    if (resultatLecture == 0)
        return 0;
    if (resultatLecture < 0)
        return 1;
    if (courriel[0] == '\0')
    {
        fprintf(erreur, "Le courriel ne peut pas etre vide.\n");
        return 1;
    }

    fprintf(sortie, "Cles publiques de l'emetteur : ");
    resultatLecture = lireLigne(entree, erreur, clesPubliques, sizeof(clesPubliques));
    if (resultatLecture == 0)
        return 0;
    if (resultatLecture < 0)
        return 1;
    if (clesPubliques[0] == '\0')
    {
        fprintf(erreur, "Les cles publiques ne peuvent pas etre vides.\n");
        return 1;
    }

    Transaction transaction = {0};
    transaction.timestamp = time(NULL);
    if (transaction.timestamp == (time_t)-1)
    {
        fprintf(erreur, "Impossible d'obtenir la date de la transaction.\n");
        return 1;
    }
    transaction.txAmount = PHASE5_TRANSACTION_COST;
    transaction.typeTx = (char *)evenements[(size_t)(choixEvenement[0] - '1')];
    transaction.Key = cle;

    int longueur = snprintf((char *)transaction.adSender,
                            sizeof(transaction.adSender), "%s", nomUtilisateur);
    if (longueur < 0 || (size_t)longueur >= sizeof(transaction.adSender))
    {
        fprintf(erreur, "Nom de demandeur trop long.\n");
        return 1;
    }
    longueur = snprintf((char *)transaction.adReceiver,
                        sizeof(transaction.adReceiver), "%s",
                        PHASE5_INSTITUTION_ACCOUNT);
    if (longueur < 0 || (size_t)longueur >= sizeof(transaction.adReceiver))
    {
        fprintf(erreur, "Destinataire trop long.\n");
        return 1;
    }

    if (!definirIdentiteEmetteur(&transaction, courriel, clesPubliques))
    {
        fprintf(erreur, "Impossible d'enregistrer l'identite de l'emetteur.\n");
        return 1;
    }

    if (!soumettreTransaction(blockchain, registry, file, &transaction))
    {
        fprintf(erreur, "Demande refusee : compte inconnu, solde insuffisant ou "
                        "parametres invalides. Aucun debit n'a ete effectue.\n");
        free(transaction.issuerEmail);
        free(transaction.issuerPublicKeys);
        return 1;
    }

    fprintf(sortie, "Demande %s acceptee; %u tokens debites. "
                    "%zu transaction(s) en attente.\n",
            transaction.typeTx, PHASE5_TRANSACTION_COST, file->size);
    free(transaction.issuerEmail);
    free(transaction.issuerPublicKeys);
    return 1;
}

static void afficherEtatPhase5(const AccountRegistry *registry,
                               const Blockchain *blockchain,
                               const TransactionQueue *file,
                               FILE *sortie)
{
    fprintf(sortie, "Blocs : %d | Transactions en attente : %zu\n",
            blockchain->nbBlocks, file->size);
    fprintf(sortie, "Soldes :\n");
    for (size_t i = 0; i < registry->count; i++)
        fprintf(sortie, "  %-12s %u tokens\n",
                registry->accounts[i].user, registry->accounts[i].solde);
}

static int lireTypeCle(FILE *entree, FILE *sortie, FILE *erreur, char typeCreation[4])
{
    char choix[16];

    fprintf(sortie, "Type de cle : 1=NCK (chiffrement), 2=NSK (signature) : ");
    int resultatLecture = lireLigne(entree, erreur, choix, sizeof(choix));
    if (resultatLecture <= 0)
        return resultatLecture;

    if (strcmp(choix, "1") == 0)
        snprintf(typeCreation, 4, "%s", "NCK");
    else if (strcmp(choix, "2") == 0)
        snprintf(typeCreation, 4, "%s", "NSK");
    else
    {
        fprintf(erreur, "Type invalide; choisissez 1 ou 2.\n");
        return -1;
    }

    return 1;
}

static int consulterPhase5(const Blockchain *blockchain,
                           FILE *entree, FILE *sortie, FILE *erreur)
{
    while (1)
    {
        char choix[16];
        fprintf(sortie,
                "\n=== Consultation du registre Phase 5 ===\n"
                "1. Afficher toute la blockchain\n"
                "2. Afficher un bloc par numero\n"
                "3. Rechercher le proprietaire d'une cle\n"
                "4. Afficher les cles d'un utilisateur\n"
                "5. Verifier si une cle est revoquee\n"
                "6. Afficher la date de creation d'une cle\n"
                "0. Retour au registre Phase 5\n"
                "Choix : ");

        int resultatLecture = lireLigne(entree, erreur, choix, sizeof(choix));
        if (resultatLecture == 0)
            return 0;
        if (resultatLecture < 0)
            continue;
        if (strcmp(choix, "0") == 0)
            return 1;

        if (strcmp(choix, "1") == 0)
        {
            if (!afficherBlockchain(blockchain, sortie))
                fprintf(erreur, "Impossible d'afficher la blockchain.\n");
        }
        else if (strcmp(choix, "2") == 0)
        {
            char numeroTexte[32];
            char *fin;
            fprintf(sortie, "Numero du bloc (genesis = 0) : ");
            resultatLecture = lireLigne(entree, erreur, numeroTexte, sizeof(numeroTexte));
            if (resultatLecture == 0)
                return 0;
            if (resultatLecture < 0)
                continue;

            long numero = strtol(numeroTexte, &fin, 10);
            if (numeroTexte[0] == '\0' || *fin != '\0' || numero < 0 || numero > INT_MAX ||
                !afficherBloc(blockchain, (int)numero, sortie))
                fprintf(erreur, "Numero de bloc invalide ou bloc inexistant.\n");
        }
        else if (strcmp(choix, "3") == 0 ||
                 strcmp(choix, "5") == 0 ||
                 strcmp(choix, "6") == 0)
        {
            char cle[MAX_BUF];
            char typeCreation[4];
            char proprietaire[HASHLENGTH];
            int revoquee;
            time_t dateCreation;

            fprintf(sortie, "Cle publique : ");
            resultatLecture = lireLigne(entree, erreur, cle, sizeof(cle));
            if (resultatLecture == 0)
                return 0;
            if (resultatLecture < 0)
                continue;
            if (cle[0] == '\0')
            {
                fprintf(erreur, "La cle ne peut pas etre vide.\n");
                continue;
            }

            resultatLecture = lireTypeCle(entree, sortie, erreur, typeCreation);
            if (resultatLecture == 0)
                return 0;
            if (resultatLecture < 0)
                continue;

            if (strcmp(choix, "3") == 0)
            {
                if (rechercherProprietaireCle(blockchain, cle, typeCreation, proprietaire))
                    fprintf(sortie, "Proprietaire : %s\n", proprietaire);
                else
                    fprintf(sortie, "Aucun proprietaire actif trouve pour cette cle.\n");
            }
            else if (strcmp(choix, "5") == 0)
            {
                if (cleEstRevoquee(blockchain, cle, typeCreation, &revoquee))
                    fprintf(sortie, "Etat de la cle : %s\n",
                            revoquee ? "REVOQUEE" : "VALIDE");
                else
                    fprintf(sortie, "Cle inconnue dans la blockchain.\n");
            }
            else if (obtenirDateCreationCle(blockchain, cle, typeCreation, &dateCreation))
            {
                fprintf(sortie, "Date de creation : ");
                ecrireDateBlockchain(sortie, dateCreation);
                fprintf(sortie, "\n");
            }
            else
            {
                fprintf(sortie, "Cle inconnue dans la blockchain.\n");
            }
        }
        else if (strcmp(choix, "4") == 0)
        {
            char utilisateur[MAX_STRING];
            fprintf(sortie, "Utilisateur : ");
            resultatLecture = lireLigne(entree, erreur, utilisateur, sizeof(utilisateur));
            if (resultatLecture == 0)
                return 0;
            if (resultatLecture < 0)
                continue;
            if (!afficherClesUtilisateur(blockchain, utilisateur, sortie))
                fprintf(erreur, "Impossible d'afficher les cles de cet utilisateur.\n");
        }
        else
        {
            fprintf(erreur, "Choix invalide; entrez une valeur de 0 a 6.\n");
        }

        if (ferror(sortie) || ferror(erreur))
            return 0;
    }
}

int bouclePhase5(FILE *entree, FILE *sortie, FILE *erreur)
{
    if (entree == NULL || sortie == NULL || erreur == NULL)
        return 0;

    AccountRegistry registry = {0};
    TransactionQueue file = {0};
    Blockchain blockchain = {0};
    initialiserFileTransactions(&file);

    if (!initialiserComptes(&registry) ||
        !initialiserBlockchain(&blockchain, DIFFICULTY))
    {
        fprintf(erreur, "Impossible d'initialiser le registre Phase 5.\n");
        detruireFileTransactions(&file);
        detruireBlockchain(&blockchain);
        return 0;
    }

    int continuer = 1;
    int succes = 1;
    while (continuer)
    {
        char choix[16];
        fprintf(sortie,
                "\n=== Registre de certification Phase 5 ===\n"
                "1. Nouvelle declaration/revocation de cle\n"
                "2. Miner le prochain bloc (%zu transaction(s) en attente)\n"
                "3. Afficher l'etat et les soldes\n"
                "4. Consultation du registre\n"
                "0. Quitter\n"
                "Choix : ",
                file.size);

        int resultatLecture = lireLigne(entree, erreur, choix, sizeof(choix));
        if (resultatLecture == 0)
        {
            if (ferror(entree))
                succes = 0;
            break;
        }
        if (resultatLecture < 0)
            continue;

        if (strcmp(choix, "0") == 0)
        {
            if (file.size == 0)
            {
                continuer = 0;
            }
            else
            {
                char choixSortie[16];
                fprintf(sortie,
                        "%zu transaction(s) sont encore en attente. "
                        "1=miner tout avant de quitter, 2=quitter en les abandonnant "
                        "(frais conserves), 0=retour au menu : ",
                        file.size);
                resultatLecture = lireLigne(entree, erreur, choixSortie,
                                            sizeof(choixSortie));
                if (resultatLecture == 0)
                {
                    if (ferror(entree))
                        succes = 0;
                    else
                        fprintf(erreur, "Fermeture avec %zu transaction(s) non minee(s); "
                                        "les frais deja debites ne sont pas rembourses.\n",
                                file.size);
                    break;
                }
                if (resultatLecture < 0 || strcmp(choixSortie, "0") == 0)
                {
                    continue;
                }
                if (strcmp(choixSortie, "1") == 0)
                {
                    int tousLesBlocsAjoutes = 1;
                    while (file.size > 0)
                    {
                        if (!traiterTransactionsEnAttente(&blockchain, &file, &registry))
                        {
                            fprintf(erreur, "Le minage a echoue; les transactions restantes "
                                            "sont conservees. La boucle reste ouverte.\n");
                            tousLesBlocsAjoutes = 0;
                            break;
                        }

                        Slist *dernierNoeud = blockchain.blocklist;
                        while (dernierNoeud->next != NULL)
                            dernierNoeud = dernierNoeud->next;
                        Block *bloc = dernierNoeud->info;
                        fprintf(sortie, "Bloc %d mine par %s : %d transaction(s). "
                                        "%zu transaction(s) restent en attente.\n",
                                bloc->index, bloc->minerName, bloc->nbTx, file.size);
                    }
                    if (tousLesBlocsAjoutes)
                        continuer = 0;
                }
                else if (strcmp(choixSortie, "2") == 0)
                {
                    fprintf(erreur, "Abandon de %zu transaction(s) en attente; "
                                    "les frais deja debites ne sont pas rembourses.\n",
                            file.size);
                    continuer = 0;
                }
                else
                {
                    fprintf(erreur, "Choix invalide; entrez 0, 1 ou 2.\n");
                }
            }
        }
        else if (strcmp(choix, "1") == 0)
        {
            if (creerDemandeDepuisEntree(&blockchain, &registry, &file,
                                         entree, sortie, erreur) == 0)
            {
                if (ferror(entree))
                    succes = 0;
                break;
            }
        }
        else if (strcmp(choix, "2") == 0)
        {
            if (file.size == 0)
            {
                fprintf(sortie, "Aucune transaction a miner.\n");
            }
            else if (traiterTransactionsEnAttente(&blockchain, &file, &registry))
            {
                Slist *dernierNoeud = blockchain.blocklist;
                while (dernierNoeud->next != NULL)
                    dernierNoeud = dernierNoeud->next;
                Block *bloc = dernierNoeud->info;
                fprintf(sortie, "Bloc %d mine par %s : %d transaction(s). "
                                "%zu transaction(s) restent en attente.\n",
                        bloc->index, bloc->minerName, bloc->nbTx, file.size);
            }
            else
            {
                fprintf(erreur, "Echec du traitement; le bloc n'a pas ete ajoute "
                                "et les transactions restent en attente.\n");
            }
        }
        else if (strcmp(choix, "3") == 0)
        {
            afficherEtatPhase5(&registry, &blockchain, &file, sortie);
        }
        else if (strcmp(choix, "4") == 0)
        {
            if (!consulterPhase5(&blockchain, entree, sortie, erreur))
            {
                if (ferror(entree) || ferror(sortie) || ferror(erreur))
                    succes = 0;
                break;
            }
        }
        else
        {
            fprintf(erreur, "Choix invalide; entrez 0, 1, 2, 3 ou 4.\n");
        }

        if (ferror(sortie) || ferror(erreur))
        {
            succes = 0;
            break;
        }
    }

    detruireFileTransactions(&file);
    detruireBlockchain(&blockchain);
    return succes;
}
