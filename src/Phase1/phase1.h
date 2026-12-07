#ifndef __PHASE_1_H__
#define __PHASE_1_H__

#include "../outils/rsa_common_header.h"
#include "../outils/utils.h"

/* API des modules d'outils partages */

/* Fonctions RSA de rsa_tools.c */

/**
 * @brief Calcule a^e modulo n.
 * @param a Base de l'exponentiation.
 * @param e Exposant.
 * @param n Modulo strictement positif.
 * @return Le reste de l'exponentiation modulaire.
 */
uint64_t puissance_mod_n(uint64_t a, uint64_t e, uint64_t n);

/**
 * @brief Genere une paire de cles RSA.
 * @param pubKey Recoit la cle publique.
 * @param privKey Recoit la cle privee.
 * @param max_prime Borne utilisee pour la generation des nombres premiers.
 * @return Aucun statut; les pointeurs de sortie doivent etre valides.
 */
void genKeysRabin(rsaKey_t *pubKey, rsaKey_t *privKey, uint64_t max_prime);

/* Fonctions de Bezout de bezout.c */

/**
 * @brief Calcule le PGCD et les coefficients de Bezout de a et b.
 * @param a Premier entier positif ou nul.
 * @param b Second entier positif ou nul.
 * @param u Recoit le premier coefficient.
 * @param v Recoit le second coefficient.
 * @return Le PGCD de a et b, avec pgcd(a,b) = a*u + b*v.
 */
int64_t bezout(uint64_t a, uint64_t b, int64_t *u, int64_t *v);

/**
 * @brief Calcule un exposant RSA derive des coefficients de Bezout.
 * @param a Premier entier.
 * @param b Modulo utilise pour ramener le coefficient.
 * @param u Recoit le coefficient ajuste, superieur a 2.
 * @param v Recoit l'autre coefficient de Bezout.
 * @return Le coefficient u ajuste.
 */
int64_t bezoutRSA(uint64_t a, uint64_t b, int64_t *u, int64_t *v);

/* Fonctions Base64 de other_base64.c */

/**
 * @brief Libere les ressources internes utilisees par le module Base64.
 */
void base64_cleanup(void);

/**
 * @brief Encode un tableau d'octets en Base64.
 * @param data Octets a encoder.
 * @param input_length Nombre d'octets a encoder.
 * @param output_length Recoit la longueur encodee, hors terminateur nul.
 * @return Texte alloue a liberer avec free(), ou NULL en cas d'echec.
 */
char *base64_encode(const unsigned char *data, size_t input_length, size_t *output_length);

/**
 * @brief Decode un texte Base64 en octets.
 * @param data Texte Base64.
 * @param input_length Longueur du texte, sans necessiter un terminateur nul.
 * @param output_length Recoit le nombre d'octets decodes.
 * @return Tableau alloue a liberer avec free(), ou NULL en cas d'echec.
 */
unsigned char *base64_decode(const char *data, size_t input_length, size_t *output_length);

/* API propre a la Phase 1 */

/**
 * @brief Affiche l'exposant et le module d'une cle RSA en hexadecimal.
 * @param key Cle dont les champs E et N sont affiches sur stdout.
 */
void afficherCle(rsaKey_t key);

/**
 * @brief Sauvegarde une paire de cles dans un fichier texte.
 *
 * Le fichier contient E et N de la cle publique sur la premiere ligne, puis E
 * et N de la cle privee sur la seconde, en hexadecimal. L'ouverture est faite
 * par openFile(); un echec d'ouverture termine le programme.
 *
 * @param nomFichier Chemin du fichier a creer ou remplacer.
 * @param keyPair Paire de cles a sauvegarder.
 */
void sauverCles(const char *nomFichier, const keyPair_t *keyPair);

/**
 * @brief Charge une paire de cles depuis le format texte de sauverCles().
 * @param nomFichier Chemin du fichier contenant les quatre valeurs hexadecimales.
 * @param keyPair Recoit les cles publique et privee.
 * @note Un echec d'ouverture via openFile() termine le programme.
 */
void chargerCles(const char *nomFichier, keyPair_t *keyPair);

/**
 * @brief Chiffre un octet avec une cle RSA publique.
 * @param caractere Octet en clair.
 * @param pubKey Cle publique (E,N).
 * @return L'octet chiffre represente par un entier sur 64 bits.
 */
uint64_t chiffrerCaractere(uint8_t caractere, rsaKey_t pubKey);

/**
 * @brief Dechiffre un entier RSA avec une cle privee et le ramene a un octet.
 * @param caractere Valeur chiffree.
 * @param priKey Cle privee (E,N).
 * @return Octet dechiffre.
 */
uint8_t dechiffrerCaractere(uint64_t caractere, rsaKey_t priKey);

/**
 * @brief Chiffre chaque octet d'un tableau en un element uint64_t.
 * @param entree Tableau d'octets en clair.
 * @param sortie Tableau de sortie contenant au moins taille uint64_t.
 * @param taille Nombre d'elements a traiter (doit etre positif ou nul).
 * @param pubKey Cle publique de chiffrement.
 */
void chiffrerTableau(const uint8_t *entree, uint64_t *sortie, int taille, rsaKey_t pubKey);

/**
 * @brief Dechiffre taille valeurs uint64_t en octets.
 * @param entree Tableau des valeurs chiffrees.
 * @param sortie Tableau de sortie contenant au moins taille octets.
 * @param taille Nombre d'elements a traiter (doit etre positif ou nul).
 * @param priKey Cle privee de dechiffrement.
 */
void dechiffrerTableau(const uint64_t *entree, uint8_t *sortie, int taille, rsaKey_t priKey);

/**
 * @brief Chiffre un fichier octet par octet.
 *
 * Le fichier produit est binaire et contient un uint64_t par octet d'entree.
 * L'ouverture ou la creation des fichiers utilise openFile().
 *
 * @param fichierIn Fichier source lu en mode binaire.
 * @param fichierOut Fichier binaire a creer ou remplacer.
 * @param pubKey Cle publique de chiffrement.
 * @note Un echec d'ouverture via openFile() termine le programme.
 */
void chiffrerFichier(const char *fichierIn, const char *fichierOut, rsaKey_t pubKey);

/**
 * @brief Dechiffre le format binaire produit par chiffrerFichier().
 *
 * Le fichier source doit contenir des valeurs uint64_t completes; le fichier
 * resultat contient un octet par valeur dechiffree.
 *
 * @param fichierIn Fichier chiffre lu en mode binaire.
 * @param fichierOut Fichier binaire a creer ou remplacer.
 * @param priKey Cle privee de dechiffrement.
 * @note Un echec d'ouverture via openFile() termine le programme.
 */
void dechiffrerFichier(const char *fichierIn, const char *fichierOut, rsaKey_t priKey);

/**
 * @brief Encode un tableau d'octets en Base64 (adaptateur du module partage).
 * @param arrBytes Donnees a encoder.
 * @param input_length Taille des donnees.
 * @param output_length Recoit la longueur du texte encode.
 * @return Texte alloue a liberer avec free(), ou NULL en cas d'echec.
 */
char *arrBytesToArrBase64(const uint8_t *arrBytes, size_t input_length, size_t *output_length);

/**
 * @brief Decode un tableau Base64 en octets (adaptateur du module partage).
 * @param arrBase64 Texte a decoder.
 * @param input_length Longueur du texte.
 * @param output_length Recoit le nombre d'octets decodes.
 * @return Tableau alloue a liberer avec free(), ou NULL en cas d'echec.
 */
unsigned char *arrBase64ToArrBytes(const char *arrBase64, size_t input_length, size_t *output_length);

/**
 * @brief Encode le contenu d'un fichier en Base64 texte.
 * @param fichierIn Fichier source lu en mode binaire.
 * @param fichierOut Fichier texte Base64 a creer ou remplacer.
 * @note Les erreurs d'ouverture et d'encodage provoquent la terminaison du programme.
 */
void fichierVersBase64(const char *fichierIn, const char *fichierOut);

/**
 * @brief Decode un fichier texte Base64 et ecrit les octets obtenus.
 * @param fichierIn Fichier Base64 source.
 * @param fichierOut Fichier binaire a creer ou remplacer.
 * @note Les erreurs d'ouverture et de decodage provoquent la terminaison du programme.
 */
void base64VersFichier(const char *fichierIn, const char *fichierOut);

#endif
