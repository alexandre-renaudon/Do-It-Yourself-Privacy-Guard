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

#endif