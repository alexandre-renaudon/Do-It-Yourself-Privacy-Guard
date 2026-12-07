#ifndef PHASE2_H_INCLUDED
#define PHASE2_H_INCLUDED

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <gmp.h>
#include "../Phase1/phase1.h"

/* API des modules d'outils partages */

/* Conversions d'entiers 32 bits de int2char.c */

/**
 * @brief Convertit quatre octets little-endian en entier non signe.
 * @param b Tableau contenant au moins quatre octets.
 * @return Entier compose a partir des quatre octets.
 */
uint32_t convert_4byte2int(uint8_t *b);

/**
 * @brief Convertit un entier en quatre octets little-endian.
 * @param nb Entier a convertir.
 * @param tab4bytes Tableau de sortie d'au moins quatre octets.
 */
void convertInt2uchar(uint32_t nb, uint8_t *tab4bytes);

/* Operations GMP de bezout.c et rsa_tools.c */

/**
 * @brief Calcule le PGCD et les coefficients de Bezout avec GMP.
 * @param a Premier entier non signe.
 * @param b Second entier non signe.
 * @param u Recoit le premier coefficient.
 * @param v Recoit le second coefficient.
 * @param r Recoit le PGCD de a et b.
 */
void Bezout_GMP(uint64_t a, uint64_t b, mpz_t u, mpz_t v, mpz_t r);

/**
 * @brief Calcule un inverse de a modulo b avec GMP.
 * @param a Entier a inverser.
 * @param b Modulo.
 * @param u Recoit le coefficient ajuste, superieur a 2.
 * @param v Recoit l'autre coefficient de Bezout.
 */
void BezoutRSA_GMP(uint64_t a, uint64_t b, mpz_t u, mpz_t v);

/**
 * @brief Genere une paire de cles RSA en utilisant les operations GMP.
 * @param pubKey Recoit la cle publique.
 * @param privKey Recoit la cle privee.
 * @param max_prime Borne utilisee pour la generation des nombres premiers.
 * @return Aucun statut; les pointeurs de sortie doivent etre valides.
 */
void genKeysRabin_GMP(rsaKey_t *pubKey, rsaKey_t *privKey, uint64_t max_prime);

/* API propre a la Phase 2 */

/**
 * @brief Calcule a^e modulo n avec GMP.
 * @param res Variable GMP initialisee recevant le resultat.
 * @param a Base de l'exponentiation.
 * @param e Exposant.
 * @param n Modulo strictement positif.
 */
void puissance_mod_n_gmp(mpz_t res, uint64_t a, uint64_t e, uint64_t n);

/**
 * @brief Interprete quatre octets little-endian comme un bloc RSA et le chiffre.
 * @param bloc Tableau de quatre octets en clair.
 * @param pubKey Cle publique RSA.
 * @return Bloc chiffre sur 64 bits; les parametres doivent etre valides.
 * @note Pour un aller-retour sans perte, le module N doit etre superieur a la
 *       valeur non signee du bloc.
 */
uint64_t chiffrerBloc(uint8_t *bloc, rsaKey_t pubKey);

/**
 * @brief Dechiffre un entier RSA et ecrit le resultat sur quatre octets little-endian.
 * @param intChiffre Bloc chiffre.
 * @param blocDechiffre Tableau de sortie d'au moins quatre octets.
 * @param privKey Cle privee RSA.
 */
void dechiffrerBloc(uint64_t intChiffre, uint8_t *blocDechiffre, rsaKey_t privKey);

/**
 * @brief Chiffre un fichier par blocs de quatre octets.
 *
 * Le fichier binaire produit commence par un uint64_t contenant la taille
 * originale, puis contient un uint64_t chiffre pour chaque bloc de quatre
 * octets (le dernier bloc est complete par des zeros).
 *
 * @param fichierEntree Fichier source lu en mode binaire.
 * @param fichierSortie Fichier chiffre a creer ou remplacer.
 * @param pubKey Cle publique de chiffrement.
 * @return 1 si la lecture, l'ecriture et les fermetures reussissent, 0 sinon.
 */
int chiffrageBlocFichier(const char *fichierEntree, const char *fichierSortie, rsaKey_t pubKey);

/**
 * @brief Dechiffre un fichier au format produit par chiffrageBlocFichier().
 *
 * Verifie l'en-tete de taille et le nombre de blocs, puis ecrit le fichier
 * original sans les octets de remplissage du dernier bloc.
 *
 * @param fichierEntree Fichier chiffre binaire.
 * @param fichierSortie Fichier dechiffre a creer ou remplacer.
 * @param privKey Cle privee de dechiffrement.
 * @return 1 si le fichier est dechiffre et ferme sans erreur, 0 sinon.
 */
int dechiffrage_bloc_fichier(const char *fichierEntree, const char *fichierSortie, rsaKey_t privKey);

/**
 * @brief Sauvegarde une cle publique sous forme de texte Base64.
 *
 * Le contenu encode est compose de E et N sur 16 chiffres hexadecimaux,
 * separes par « : ».
 *
 * @param pubKey Cle publique a sauvegarder.
 * @param fichierSortie Fichier texte Base64 a creer ou remplacer.
 * @return 1 si le fichier est ecrit et ferme sans erreur, 0 sinon.
 */
int sauvegarder_cle_publique_base64(rsaKey_t pubKey, const char *fichierSortie);

/**
 * @brief Charge une cle publique depuis le format Base64 produit ci-dessus.
 * @param fichierEntree Fichier contenant le texte Base64.
 * @param pubKey Recoit les champs E et N.
 * @return 1 si le fichier, le decodage et le format sont valides, 0 sinon.
 */
int charger_cle_publique_base64(const char *fichierEntree, rsaKey_t *pubKey);

/**
 * @brief Encode un fichier binaire chiffre en texte Base64.
 * @param fichierEntree Fichier chiffre binaire.
 * @param fichierSortie Fichier texte Base64 a creer ou remplacer.
 * @return 1 si la conversion et les fermetures reussissent, 0 sinon.
 */
int conversion_binaire_chiffre_vers_base64(const char *fichierEntree, const char *fichierSortie);

/**
 * @brief Decode un fichier texte Base64 vers le format binaire chiffre.
 *
 * Les espaces blancs du texte sont ignores; les caracteres et le padding
 * doivent former un Base64 valide.
 *
 * @param fichierBase64 Fichier texte Base64.
 * @param fichierSortie Fichier binaire a creer ou remplacer.
 * @return 1 si le contenu est decode et ecrit sans erreur, 0 sinon.
 */
int conversion_base64_vers_binaire_chiffre(const char *fichierBase64, const char *fichierSortie);

#endif // PHASE2_H_INCLUDED
