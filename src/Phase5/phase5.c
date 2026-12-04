#include "phase5.h"

#include <limits.h>

/**
 * @brief Calcule le SHA-256 d'un segment et l'écrit en hexadécimal.
 * @param donnees Octets à hacher.
 * @param longueur Nombre d'octets.
 * @param hashHex Tableau de sortie de taille HASHLENGTH.
 */
static void calculerHash(const BYTE *donnees, size_t longueur, BYTE hashHex[HASHLENGTH])
{
    uint8_t hash[SHA256_BLOCK_SIZE];
    SHA256_CTX contexte;

    sha256_init(&contexte);
    sha256_update(&contexte, donnees, longueur);
    sha256_final(&contexte, hash);

    for (size_t i = 0; i < SHA256_BLOCK_SIZE; i++)
        snprintf((char *)&hashHex[2 * i], 3, "%02x", (unsigned int)hash[i]);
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
    int longueur;

    if (bloc == NULL || hashHex == NULL)
        return 0;

        longueur = snprintf(contenu, sizeof(contenu), "%d|%lld|%s|%s|%d|%.*s|%.*s|%ld",
                        bloc->index, (long long)bloc->timestamp,
                        (const char *)bloc->previousHash,
                        (const char *)bloc->merkleTree,bloc->nbTx,
                        MAX_STRING - 1,bloc->minerName,
                        MAX_STRING - 1, bloc->comment, bloc->nonce);
    if (longueur < 0 || (size_t)longueur >= sizeof(contenu))
        return 0;

    calculerHash((const BYTE *)contenu, (size_t)longueur, hashHex);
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
    free(transaction);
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

    if ((transaction->typeTx != NULL && copie->typeTx == NULL) ||
        (transaction->Key != NULL && copie->Key == NULL) ||
        (transaction->Signature != NULL && copie->Signature == NULL))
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

/*
 * TODO PHASE 5 — Question 4 : hashes des transactions, des blocs et Merkle
 *
 * - Serialiser chaque transaction de façon déterministe (champs fixes et
 *   chaînes préfixées par leur longueur), puis calculer son txid. Le modèle
 *   de bc_rsa.h indique txid = hash(hash(transaction)).
 * - Ajouter les fonctions indicatives suivantes. Elles doivent appeler
 *   calculerHash() pour hacher les octets sérialisés au lieu de réécrire
 *   SHA-256 :
 *
 *   static int calculerHashTransaction(Transaction *transaction);
 *   static int calculerRacineMerkle(const Slist *transactions, int nbTx,
 *                                   BYTE racine[HASHLENGTH]);
 *
 * - Pour l'arbre de Merkle, hacher les txid des feuilles, concaténer puis
 *   hacher les paires de noeuds; si un niveau contient un nombre impair de
 *   noeuds, dupliquer le dernier, comme décrit dans rsa_bc.txt.
 * - Compléter calculerHashBloc() pour sérialiser tous les champs qui
 *   définissent le bloc, puis hacher ce contenu avec calculerHash(). Le hash
 *   du bloc doit inclure son hash précédent et sa racine de Merkle.
 * - Phase4 : calculerSHA() ne traite que le contenu d'un fichier; ce n'est
 *   pas la bonne fonction pour les structures en mémoire. Les fonctions de
 *   signature signerFichierSHA() et verifierSignatureSHA() ne sont pas
 *   nécessaires aux questions 4, 5 ou 6. La primitive SHA-256 sous-jacente
 *   est déjà appelée par calculerHash().
 *
 * TODO PHASE 5 — Question 5 : minage et création de blocs
 *
 * - Construire un bloc depuis les transactions en attente, en respectant
 *   MAXTX. Préparer son index, son horodatage, le hash précédent, le mineur,
 *   la liste de transactions, le nombre de transactions et la racine de
 *   Merkle.
 * - Miner le bloc en faisant varier le nonce jusqu'à ce que le hash commence
 *   par blockchain->difficulty caractères '0'. Ne pas appliquer cette
 *   preuve de travail au genesis non miné.
 * - Ajouter le bloc à la fin de la blockchain seulement après la réussite
 *   de sa construction et de son minage; préserver les transactions en file
 *   si une étape échoue.
 * - La boucle principale doit choisir un mineur parmi les utilisateurs,
 *   vérifier les transactions et créditer la récompense du mineur en tokens
 *   (strictement inférieure au coût N payé par le demandeur).
 *
 *   static int minerBloc(Block *bloc, int difficulte);
 *   static int creerEtAjouterBloc(Blockchain *blockchain,
 *                                 TransactionQueue *file,
 *                                 const char *nomMineur);
 *
 * TODO PHASE 5 — Question 6 : vérification d'intégrité
 *
 * - Vérifier que la liste commence par le genesis attendu et que les comptes
 *   de blocs et de transactions correspondent aux éléments réellement liés.
 * - Recalculer le hash de chaque transaction, la racine de Merkle et le hash
 *   de chaque bloc; comparer les valeurs recalculées aux champs stockés.
 * - Pour chaque bloc après le genesis, vérifier l'index, le lien
 *   previousHash vers le hash du bloc précédent et la difficulté de minage.
 * - Retourner un statut d'échec explicite au premier élément incohérent et
 *   ne pas modifier la blockchain pendant la vérification.
 *
 *   static int verifierIntegriteBlockchain(const Blockchain *blockchain);
 *
 * Les signatures ci-dessus sont des indications de conception.
 */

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
    int ecrit = snprintf(tampon + *position, capacite - *position, "%zu:", longueur);

    if (ecrit < 0 || (size_t)ecrit >= capacite - *position)
        return 0;

    *position += (size_t)ecrit;
    if (longueur + 1 >= capacite - *position)
        return 0;

    memcpy(tampon + *position, texte, longueur);
    *position += longueur;
    tampon[(*position)++] = ';';
    return 1;
}

static int ajouterChampNombre(char *tampon, size_t capacite, size_t *position, long long valeur)
{
    int ecrit = snprintf(tampon + *position, capacite - *position, "%lld;", valeur);

    if (ecrit < 0 || (size_t)ecrit >= capacite - *position)
        return 0;

    *position += (size_t)ecrit;
    return 1;
}

static int calculerTxid(const Transaction *transaction, BYTE txid[HASHLENGTH])
{
    if (transaction == NULL || txid == NULL)
        return 0;

    const char *expediteur = (const char *)transaction->adSender;
    const char *destinataire = (const char *)transaction->adReceiver;
    const char *type = (transaction->typeTx != NULL) ? transaction->typeTx : "";
    const char *cle = (transaction->Key != NULL) ? transaction->Key : "";
    const char *signature = (transaction->Signature != NULL) ? transaction->Signature : "";

    size_t lExpediteur = longueurBornee(expediteur, HASHLENGTH - 1);
    size_t lDestinataire = longueurBornee(destinataire, HASHLENGTH - 1);
    size_t lType = strlen(type);
    size_t lCle = strlen(cle);
    size_t lSignature = strlen(signature);
    size_t lCommentaire = longueurBornee(transaction->comment, MAX_STRING - 1);

    size_t capacite = lExpediteur + lDestinataire + lType + lCle + lSignature + lCommentaire + 256;
    char *contenu = malloc(capacite);
    size_t position = 0;
    BYTE premierHash[HASHLENGTH];

    if (contenu == NULL)
        return 0;

    if (!ajouterChampNombre(contenu, capacite, &position, (long long)transaction->timestamp) ||
        !ajouterChampTexte(contenu, capacite, &position, expediteur, lExpediteur) ||
        !ajouterChampTexte(contenu, capacite, &position, destinataire, lDestinataire) ||
        !ajouterChampNombre(contenu, capacite, &position, (long long)transaction->txAmount) ||
        !ajouterChampTexte(contenu, capacite, &position, type, lType) ||
        !ajouterChampTexte(contenu, capacite, &position, cle, lCle) ||
        !ajouterChampTexte(contenu, capacite, &position, signature, lSignature) ||
        !ajouterChampTexte(contenu, capacite, &position, transaction->comment, lCommentaire))
    {
        free(contenu);
        return 0;
    }

    calculerHash((const BYTE *)contenu, position, premierHash);
    free(contenu);

    calculerHash(premierHash, HASHLENGTH - 1, txid);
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
    if (blockchain == NULL || blockchain->blocklist == NULL || blockchain->nbBlocks <= 0)
    {
        fprintf(stderr, "Blockchain invalide : aucun bloc (le genesis est absent).\n");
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
