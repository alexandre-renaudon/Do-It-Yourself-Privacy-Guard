#ifndef PHASE5_H
#define PHASE5_H

#include "../outils/bc_rsa.h"

typedef struct transaction_queue {
    Slist *front;
    Slist *rear;
    size_t size;
} TransactionQueue;

/**
 * @brief Initialise une blockchain avec un bloc genesis vide et non mine.
 *
 * La blockchain doit être initialisée à zéro avant le premier appel.
 * La difficulté doit être comprise entre 0 et SHA256_BLOCK_SIZE * 2.
 *
 * @param blockchain Blockchain à initialiser.
 * @param difficulty Nombre de zéros hexadécimaux requis pour le minage.
 * @return 1 en cas de succès, 0 si les paramètres sont invalides ou si une
 *         allocation échoue.
 */
int initialiserBlockchain(Blockchain *blockchain, int difficulty);

/**
 * @brief Libère les blocs et transactions possédés par la blockchain.
 * @param blockchain Blockchain à libérer.
 */
void detruireBlockchain(Blockchain *blockchain);

/**
 * @brief Initialise une file FIFO de transactions vide.
 * @param file File à initialiser.
 */
void initialiserFileTransactions(TransactionQueue *file);

/**
 * @brief Ajoute une copie indépendante d'une transaction à la fin de la file.
 *
 * Les champs textuels facultatifs de la transaction sont copiés. La file
 * possède cette copie et ne modifie pas la transaction fournie.
 *
 * @param file File de transactions.
 * @param transaction Transaction à copier et à ajouter.
 * @return 1 en cas de succès, 0 si les paramètres sont invalides ou si une
 *         allocation échoue.
 */
int ajouterTransactionFile(TransactionQueue *file, const Transaction *transaction);

/**
 * @brief Retire la transaction en tête de file.
 *
 * La transaction retournée appartient à l'appelant, qui doit la libérer avec
 * detruireTransaction().
 *
 * @param file File de transactions.
 * @return Transaction retirée, ou NULL si la file est vide ou invalide.
 */
Transaction *retirerTransactionFile(TransactionQueue *file);

/**
 * @brief Libère une transaction allouée par la file ou retirée de celle-ci.
 * @param transaction Transaction à libérer.
 */
void detruireTransaction(Transaction *transaction);

/**
 * @brief Vide la file et libère toutes ses transactions.
 * @param file File de transactions à détruire.
 */
void detruireFileTransactions(TransactionQueue *file);


/**
 * @brief Calcule le txid d'une transaction et l'écrit dans son champ txid.
 *
 * txid = hash(hash(contenu de la transaction)). Le txid lui-même n'est pas haché.
 *
 * @param transaction Transaction à compléter.
 * @return 1 en cas de succès, 0 si le paramètre est invalide ou si une
 *         allocation échoue.
 */
int calculerHashTransaction(Transaction *transaction);

/**
 * @brief Calcule la racine de l'arbre de Merkle d'une liste de transactions.
 *
 * Sans transaction (genesis), la racine est le hash d'un contenu vide.
 *
 * @param transactions Liste de Transaction*.
 * @param nbTx Nombre exact de transactions de la liste.
 * @param racine Tableau de sortie de taille HASHLENGTH.
 * @return 1 en cas de succès, 0 si les paramètres sont invalides, si la liste
 *         ne contient pas nbTx transactions ou si une allocation échoue.
 */
int calculerRacineMerkle(const Slist *transactions, int nbTx, BYTE racine[HASHLENGTH]);

/**
 * @brief Mine un bloc en faisant varier le nonce jusqu'à respecter la difficulté.
 *
 * Tous les champs du bloc doivent être remplis avant le minage.
 *
 * @param bloc Bloc à miner.
 * @param difficulte Nombre de zéros hexadécimaux requis au début du hash.
 * @return 1 si le bloc a été miné, 0 si les paramètres sont invalides.
 */
int minerBloc(Block *bloc, int difficulte);

/**
 * @brief Crée le bloc suivant avec les transactions en attente, le mine et l'ajoute à la blockchain.
 *
 * Prend au plus MAXTX transactions de la file. En cas d'échec, la blockchain
 * n'est pas modifiée et les transactions restent dans la file.
 *
 * @param blockchain Blockchain à compléter.
 * @param file File des transactions en attente.
 * @param nomMineur Nom du mineur.
 * @return 1 si le bloc a été ajouté, 0 sinon.
 */
int creerEtAjouterBloc(Blockchain *blockchain, TransactionQueue *file, const char *nomMineur);

/**
 * @brief Vérifie l'intégrité de la blockchain sans la modifier.
 *
 * Affiche sur la sortie d'erreur la première incohérence trouvée.
 *
 * @param blockchain Blockchain à vérifier.
 * @return 1 si la blockchain est valide, 0 sinon.
 */
int verifierIntegriteBlockchain(const Blockchain *blockchain);


#endif
