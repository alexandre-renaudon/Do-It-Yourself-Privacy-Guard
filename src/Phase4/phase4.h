#ifndef PHASE4_H
#define PHASE4_H

#include "../Phase3/phase3.h"
#include "../outils/Sha256/Sha256/sha256.h"

int calculerSHA(const char *nomFichier, char digestHex[SHA256_BLOCK_SIZE * 2 + 1]);
int signerFichierSHA(const char *fileIn, const char *fileOut, rsaKey_t clePrivee);
int verifierSignatureSHA(const char *fileIn, const char *fichierSignatureBin, rsaKey_t clePublique);
int signerDigestChiffreSHA(const char *fileIn, const char *fichierDigestChiffre, const char *fichierSignatureBin, rsaKey_t clePubliqueChiffrement, rsaKey_t clePriveeSignature);
int verifierDigestChiffreSHA(const char *fileIn, const char *fichierSignatureBin, rsaKey_t clePubliqueSignature, rsaKey_t clePriveeChiffrement);

#endif