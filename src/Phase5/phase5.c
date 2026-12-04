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
