#ifndef PHASE5_H
#define PHASE5_H

#include "../outils/bc_rsa.h"

/**
 * @brief File FIFO de transactions en attente d'inclusion dans un bloc.
 *
 * Les noeuds sont détenus par la file et référencent des copies de
 * Transaction. front désigne le prochain élément à retirer, rear le dernier
 * élément ajouté, et size le nombre d'éléments actuellement en attente.
 */
typedef struct transaction_queue {
    Slist *front;
    Slist *rear;
    size_t size;
} TransactionQueue;

#define PHASE5_INSTITUTION_ACCOUNT "institution"
#define PHASE5_INITIAL_USER_TOKENS 100U
#define PHASE5_INITIAL_INSTITUTION_TOKENS 1000U
#define PHASE5_TRANSACTION_COST 10U
#define PHASE5_MINER_REWARD 2U

/**
 * @brief Registre fixe des comptes utilisateurs et du compte de l'institution.
 *
 * accounts contient au plus MAX_USERS comptes utilisateurs et un compte
 * institutionnel. Seuls les éléments de l'intervalle [0, count) sont valides;
 * count est fixé par initialiserComptes().
 */
typedef struct account_registry {
    Account accounts[MAX_USERS + 1];
    size_t count;
} AccountRegistry;

/**
 * @brief Crée les comptes user1..userN et le compte de l'institution.
 *
 * Chaque utilisateur reçoit PHASE5_INITIAL_USER_TOKENS tokens et
 * l'institution reçoit PHASE5_INITIAL_INSTITUTION_TOKENS.
 *
 * @param registry Registre de comptes à initialiser.
 * @return 1 en cas de succès, 0 si le pointeur est invalide.
 */
int initialiserComptes(AccountRegistry *registry);

/**
 * @brief Recherche un compte dans le registre.
 * @param registry Registre de comptes.
 * @param nom Nom exact du compte.
 * @return Pointeur vers le compte, ou NULL si le registre ou le nom est invalide.
 */
Account *trouverCompte(AccountRegistry *registry, const char *nom);

/**
 * @brief Débite un montant positif si le compte en possède suffisamment.
 * @param registry Registre de comptes.
 * @param nom Nom du compte à débiter.
 * @param montant Nombre de tokens à débiter.
 * @return 1 si le débit est effectué, 0 sinon.
 */
int debiterTokens(AccountRegistry *registry, const char *nom, uint32_t montant);

/**
 * @brief Crédite un montant positif si le solde ne dépasse pas UINT32_MAX.
 * @param registry Registre de comptes.
 * @param nom Nom du compte à créditer.
 * @param montant Nombre de tokens à créditer.
 * @return 1 si le crédit est effectué, 0 sinon.
 */
int crediterTokens(AccountRegistry *registry, const char *nom, uint32_t montant);

/**
 * @brief Transfère atomiquement des tokens entre deux comptes.
 * @param registry Registre de comptes.
 * @param expediteur Compte débité.
 * @param destinataire Compte crédité.
 * @param montant Nombre positif de tokens à transférer.
 * @return 1 si le transfert est effectué, 0 en cas d'erreur ou de solde insuffisant.
 */
int transfererTokens(AccountRegistry *registry, const char *expediteur,
                     const char *destinataire, uint32_t montant);

/**
 * @brief Règle le coût d'une demande puis verse la récompense du mineur.
 *
 * Le demandeur paie d'abord le coût à l'institution, qui verse ensuite la
 * récompense au mineur. Le règlement est atomique : aucun solde ne change si
 * une validation échoue. La récompense doit être strictement inférieure au coût.
 *
 * @param registry Registre de comptes.
 * @param demandeur Utilisateur qui paie la demande.
 * @param mineur Utilisateur récompensé.
 * @param cout Coût positif payé à l'institution.
 * @param recompense Récompense positive, strictement inférieure au coût.
 * @return 1 si le règlement est effectué, 0 sinon.
 */
int reglerTransactionTokens(AccountRegistry *registry, const char *demandeur,
                            const char *mineur, uint32_t cout, uint32_t recompense);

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
 * @brief Valide et met en file une demande en débitant son coût à l'utilisateur.
 *
 * Les événements NCK, RCK, NSK et RSK sont acceptés seulement s'ils sont
 * cohérents avec les clés déjà minées et les événements antérieurs en attente.
 * Le demandeur doit être un utilisateur du registre, le destinataire
 * l'institution, la clé publique non vide et le montant égal à
 * PHASE5_TRANSACTION_COST. Le débit est transféré à l'institution et annulé si
 * l'ajout à la file échoue.
 *
 * @param blockchain Blockchain contenant l'historique miné.
 * @param registry Registre des comptes.
 * @param file File des transactions en attente.
 * @param transaction Demande à valider, copier et mettre en file.
 * @return 1 si la demande est acceptée et débitée, 0 sinon.
 */
int soumettreTransaction(const Blockchain *blockchain, AccountRegistry *registry,
                         TransactionQueue *file,
                         const Transaction *transaction);

/**
 * @brief Mine les transactions en attente et verse la récompense du mineur.
 *
 * Le lot contient au plus MAXTX transactions. Le mineur est choisi au hasard
 * parmi les utilisateurs pouvant recevoir la récompense. Les transactions
 * sont revalidées avant le minage; en cas d'échec, le lot reste en file et la
 * récompense n'est pas conservée.
 *
 * @param blockchain Blockchain à compléter.
 * @param file File de transactions en attente.
 * @param registry Registre des comptes.
 * @return 1 si un bloc a été ajouté et son mineur récompensé, 0 sinon.
 */
int traiterTransactionsEnAttente(Blockchain *blockchain, TransactionQueue *file,
                                 AccountRegistry *registry);

/**
 * @brief Lance la boucle interactive du registre de certification Phase 5.
 *
 * Initialise ses comptes, sa blockchain et sa file, puis permet de soumettre
 * des déclarations/révocations, de miner les transactions en attente et de
 * consulter les soldes. Les flux sont paramétrables pour faciliter les tests;
 * l'application utilisera stdin, stdout et stderr.
 *
 * @param entree Flux de commandes utilisateur.
 * @param sortie Flux des menus et messages d'information.
 * @param erreur Flux des erreurs et refus de demandes.
 * @return 1 si la boucle se termine normalement, 0 si l'initialisation ou un
 *         flux échoue.
 */
int bouclePhase5(FILE *entree, FILE *sortie, FILE *erreur);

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

/**
 * @brief Affiche toute la blockchain, bloc par bloc, avec leurs transactions.
 *
 * Pour chaque bloc : numéro, date (UTC), mineur, commentaire, nonce, hash précédent,
 * racine de Merkle, hash du bloc, puis les champs principaux de ses transactions.
 *
 * @param blockchain Blockchain à afficher.
 * @param sortie Flux d'affichage.
 * @return 1 si l'affichage réussit, 0 si la blockchain est vide ou si un paramètre est invalide.
 */
int afficherBlockchain(const Blockchain *blockchain, FILE *sortie);

/**
 * @brief Affiche un seul bloc, recherché par son numéro (Block.index, 0 pour le genesis).
 * @param blockchain Blockchain à consulter.
 * @param numero Numéro du bloc.
 * @param sortie Flux d'affichage.
 * @return 1 si le bloc a été affiché, 0 s'il n'existe pas ou si un paramètre est invalide.
 */
int afficherBloc(const Blockchain *blockchain, int numero, FILE *sortie);

/**
 * @brief Cherche le propriétaire d'une clef en rejouant les événements minés dans l'ordre.
 *
 * Règles appliquées à chaque événement (voir validerEvenementCle) : une déclaration
 * NCK ou NSK n'est valide que pour une clef inconnue ou pour son propriétaire, et une
 * révocation RCK ou RSK que pour le propriétaire d'une clef non révoquée. NCK et RCK
 * concernent les clefs de chiffrement, NSK et RSK les clefs de signature. Le
 * propriétaire est l'émetteur de la déclaration valide la plus récente, tant que la
 * clef n'a pas été révoquée.
 *
 * @param blockchain Blockchain à parcourir.
 * @param cle Clef recherchée (non vide).
 * @param typeCreation "NCK" pour une clef de chiffrement, "NSK" pour une clef de signature.
 * @param proprietaire Reçoit l'identité du propriétaire (tableau de taille HASHLENGTH), vide en cas d'échec.
 * @return 1 si une déclaration correspondante non révoquée est trouvée, 0 sinon (clef inconnue,
 *         révoquée ou paramètres invalides).
 */
int rechercherProprietaireCle(const Blockchain *blockchain, const char *cle,
                              const char *typeCreation, char proprietaire[HASHLENGTH]);

/**
 * @brief Affiche toutes les clefs d'un utilisateur avec leur type, leur bloc de déclaration et leur état.
 *
 * Les événements minés sont rejoués dans l'ordre avec les mêmes règles que
 * rechercherProprietaireCle(). L'état final est VALIDE ou REVOQUEE.
 *
 * @param blockchain Blockchain à parcourir.
 * @param utilisateur Identité de l'utilisateur (champ adSender).
 * @param sortie Flux d'affichage.
 * @return 1 si la recherche et l'affichage réussissent (même sans clef), 0 si un paramètre est invalide.
 */
int afficherClesUtilisateur(const Blockchain *blockchain, const char *utilisateur, FILE *sortie);

/**
 * @brief Indique si une clef est révoquée, d'après le dernier événement valide la concernant.
 * @param blockchain Blockchain à parcourir.
 * @param cle Clef examinée (non vide).
 * @param typeCreation "NCK" pour une clef de chiffrement, "NSK" pour une clef de signature.
 * @param revoquee Reçoit 1 si la clef est révoquée, 0 sinon.
 * @return 1 si la clef existe dans le registre, 0 si elle est inconnue ou si un paramètre est invalide.
 */
int cleEstRevoquee(const Blockchain *blockchain, const char *cle, const char *typeCreation, int *revoquee);

/**
 * @brief Retourne l'horodatage de la déclaration valide la plus récente d'une clef.
 *
 * Une clef révoquée reste présente dans l'historique : sa date de déclaration
 * est donc retournée même si son état actuel est révoqué. Les événements en
 * attente ne sont pas pris en compte.
 *
 * @param blockchain Blockchain à parcourir.
 * @param cle Clef examinée (non vide).
 * @param typeCreation "NCK" pour une clef de chiffrement, "NSK" pour une clef de signature.
 * @param dateCreation Reçoit le timestamp de la déclaration.
 * @return 1 si la clef a été déclarée, 0 si elle est inconnue ou si un paramètre est invalide.
 */
int obtenirDateCreationCle(const Blockchain *blockchain, const char *cle,
                           const char *typeCreation, time_t *dateCreation);

/**
 * @brief Définit l'identité de l'émetteur d'une transaction.
 *
 * La transaction doit être initialisée sans identité. Les deux champs sont
 * copiés et doivent être non vides. En cas d'échec, la transaction reste
 * inchangée.
 *
 * @param transaction Transaction à compléter.
 * @param courriel Courriel de l'émetteur.
 * @param clesPubliques Clés publiques de l'émetteur.
 * @return 1 si l'identité est définie, 0 si les paramètres sont invalides ou
 *         si une allocation échoue.
 */
int definirIdentiteEmetteur(Transaction *transaction, const char *courriel,
                            const char *clesPubliques);

/**
 * @brief Affiche l'identité complète de l'émetteur d'une transaction.
 * @param transaction Transaction à afficher.
 * @param sortie Flux de sortie.
 * @return 1 si l'identité est présente et affichée, 0 sinon.
 */
int afficherIdentiteEmetteur(const Transaction *transaction, FILE *sortie);

/**
 * @brief Vérifie qu'un événement de clef est cohérent avec l'historique miné et la file.
 *
 * Contrôle le type d'événement, la clef et l'émetteur non vides, puis :
 * - déclaration : la clef doit être inconnue, ou déjà déclarée par le même émetteur ;
 * - révocation : la clef doit exister, ne pas être déjà révoquée et appartenir à l'émetteur.
 * Les nombrePrecedentes premières transactions de la file sont rejouées avant
 * la validation, ce qui permet de contrôler correctement les lots et événements
 * successifs portant sur la même clef.
 *
 * @param blockchain Blockchain à consulter.
 * @param file File des transactions en attente.
 * @param nombrePrecedentes Nombre de transactions précédentes à rejouer.
 * @param transaction Transaction à valider.
 * @return 1 si l'événement est valide, 0 sinon.
 */
int validerEvenementCle(const Blockchain *blockchain, const TransactionQueue *file,
                        size_t nombrePrecedentes, const Transaction *transaction);

#endif
