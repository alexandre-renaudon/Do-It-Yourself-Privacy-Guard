#ifndef PHASE4_H
#define PHASE4_H

#include "../Phase3/phase3.h"
#include "../outils/Sha256/Sha256/sha256.h"

/**
 * @brief Calcule le SHA-256 d'un fichier et le formate en hexadecimal minuscule.
 * @param nomFichier Fichier source lu en mode binaire.
 * @param digestHex Tableau de sortie de SHA256_BLOCK_SIZE * 2 + 1 octets,
 *        incluant le terminateur nul.
 * @return 1 si le fichier est lu et ferme sans erreur, 0 si un argument ou
 *         une operation de fichier echoue.
 */
int calculerSHA(const char *nomFichier, char digestHex[SHA256_BLOCK_SIZE * 2 + 1]);

/**
 * @brief Calcule le digest d'un fichier et le transforme avec une cle RSA privee.
 *
 * Le fichier resultat est binaire : un uint64_t indiquant la longueur (64),
 * suivi de 16 valeurs uint64_t, chacune correspondant a un bloc de quatre
 * caracteres du digest hexadecimal.
 *
 * @param fileIn Fichier dont le digest est calcule.
 * @param fileOut Fichier binaire de signature a creer ou remplacer.
 * @param clePrivee Cle privee RSA utilisee pour la transformation.
 * @return 1 si le digest est ecrit avec succes, 0 si les arguments, la cle,
 *         le module RSA, ou une operation de fichier sont invalides.
 */
int signerFichierSHA(const char *fileIn, const char *fileOut, rsaKey_t clePrivee);

/**
 * @brief Compare le digest du fichier avec celui recupere depuis sa signature.
 *
 * Le fichier de signature doit respecter le format binaire de signerFichierSHA().
 * La cle publique doit correspondre a la cle privee utilisee pour signer.
 *
 * @param fileIn Fichier dont le digest est recalcule.
 * @param fichierSignatureBin Fichier binaire de signature.
 * @param clePublique Cle publique RSA correspondante.
 * @return 1 si le digest signe correspond au fichier, 0 si la signature est
 *         invalide ou si un argument, une cle ou une operation de fichier echoue.
 */
int verifierSignatureSHA(const char *fileIn, const char *fichierSignatureBin, rsaKey_t clePublique);

/**
 * @brief Chiffre un digest avec une cle publique puis signe le resultat.
 *
 * fichierDigestChiffre recoit l'intermediaire binaire produit par
 * signerFichierSHA() avec clePubliqueChiffrement. fichierSignatureBin recoit
 * ensuite le resultat binaire de chiffrageBlocFichier() avec
 * clePriveeSignature. Les trois chemins doivent etre distincts.
 *
 * @param fileIn Fichier a proteger.
 * @param fichierDigestChiffre Fichier intermediaire contenant le digest chiffre.
 * @param fichierSignatureBin Fichier final contenant la signature de l'intermediaire.
 * @param clePubliqueChiffrement Cle publique du destinataire du digest.
 * @param clePriveeSignature Cle privee de l'emetteur de la signature.
 * @return 1 si les deux fichiers sont produits, 0 si les arguments, les cles,
 *         les modules ou une operation de fichier sont invalides.
 */
int signerDigestChiffreSHA(const char *fileIn, const char *fichierDigestChiffre, const char *fichierSignatureBin, rsaKey_t clePubliqueChiffrement, rsaKey_t clePriveeSignature);

/**
 * @brief Verifie une signature et dechiffre le digest avec la cle privee du destinataire.
 *
 * La cle publique de signature doit correspondre a clePriveeSignature utilisee
 * dans signerDigestChiffreSHA(); clePriveeChiffrement doit correspondre a la
 * cle publique de chiffrement. Le fichier signe est un binaire au format de
 * chiffrageBlocFichier().
 *
 * @param fileIn Fichier dont le digest est recalcule.
 * @param fichierSignatureBin Fichier binaire signe.
 * @param clePubliqueSignature Cle publique de verification de l'emetteur.
 * @param clePriveeChiffrement Cle privee qui dechiffre le digest.
 * @return 1 si le digest recupere correspond au fichier, 0 si la signature est
 *         invalide ou si un argument, une cle ou une operation de fichier echoue.
 */
int verifierDigestChiffreSHA(const char *fileIn, const char *fichierSignatureBin, rsaKey_t clePubliqueSignature, rsaKey_t clePriveeChiffrement);

#endif