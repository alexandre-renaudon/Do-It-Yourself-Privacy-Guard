#include "phase2.h"

void puissance_mod_n_gmp(mpz_t res, uint64_t a, uint64_t e, uint64_t n) {

    mpz_t base, mod;
    mpz_inits(base, mod, NULL);

    mpz_set_ui(base, a);
    mpz_set_ui(mod, n);

    mpz_powm_ui(res, base, e, mod);

    //Liberation memoire variables mpz allouees dans la fct
    mpz_clears(base, mod, NULL);
}

uint64_t chiffrerBloc(uint8_t *bloc, rsaKey_t pubKey) {
    mpz_t blocChiffre;
    mpz_init(blocChiffre);

    uint32_t blocInt = convert_4byte2int(bloc);
    // assert(pubkey.N > blocInt); // Si inferieur ou egal => Perte de la valeur chiffree
    puissance_mod_n_gmp(blocChiffre, blocInt, pubKey.E, pubKey.N);

    uint64_t intChiffre = mpz_get_ui(blocChiffre);
    //Ok tant que N <= uint64_t (Donc devrait commencer a deconner lorsque max_prime depasse 2^32 lors de la generation de cles)

    mpz_clear(blocChiffre);

    return intChiffre;
}

void dechiffrerBloc(uint64_t intChiffre, uint8_t *blocDechiffre, rsaKey_t privKey) {
    mpz_t intDechiffre;
    mpz_init(intDechiffre);

    puissance_mod_n_gmp(intDechiffre, intChiffre, privKey.E, privKey.N);
    //Puisqu'on a entre un uint32 dans chiffreBloc, lors du dechiffrage on devrait egalement se retrouver avec uint32
    uint32_t blocInt = mpz_get_ui(intDechiffre);

    convertInt2uchar(blocInt, blocDechiffre);

    mpz_clear(intDechiffre);
}

void chiffrageBlocFichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t pubKey) {
    /// \brief chiffre un fichier par bloc, en ayant comme 1er bloc en en-tete la taille du fichier a chiffrer
    FILE* entree = openFile(fichierEntree, "rb");
    FILE* sortie = openFile(fichierSortie, "wb");
    block_t blocLu;
    int cptCaractere = 0;
    uint64_t blocChiffre;

    fseek(entree, 0, SEEK_END);
    if (ftell(entree) == -1) {
        fprintf(stderr, "Impossible de trouver la position dans le fichier");
        closeFile(entree);
        closeFile(sortie);
        exit(5);
    }

    uint64_t nbOctetEntree = ftell(entree);

    //Taille du fichier pre-cryption mis en en-tete du fichier crypte.
    fwrite(&nbOctetEntree, sizeof(uint64_t), 1, sortie);

    rewind(entree);

    while ((cptCaractere = fread(blocLu, sizeof(uint8_t), 4, entree)) == 4) {
        blocChiffre = chiffrerBloc(blocLu, pubKey);
        fwrite(&blocChiffre, sizeof(uint64_t), 1, sortie);
    }

    //Remplissage si un block n'est pas rempli
    if (cptCaractere > 0 && cptCaractere < 4) {
        for (;cptCaractere < 4; ++cptCaractere) {
            blocLu[cptCaractere] = 0;
        }
        blocChiffre = chiffrerBloc(blocLu, pubKey);
        fwrite(&blocChiffre, sizeof(uint64_t), 1, sortie);
    }

    closeFile(entree);
    closeFile(sortie);

    ///N.B : Ne pas oublier de faire la verification d'erreurs pour les fread fwrite + peut etre transformer la fonction en int pour ne pas exit
    ///s'il y a erreur de position par ex
}

void dechiffrage_bloc_fichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t privKey) {
    /// \brief dechiffre un fichier par bloc, en ayant comme 1er bloc en en-tete la taille du fichier a dechiffrer
    FILE* entree = openFile(fichierEntree, "rb");
    FILE* sortie = openFile(fichierSortie, "wb");
    
    uint64_t nbOctetsOriginaux = 0;
    uint64_t octetsEcrits = 0;
    uint64_t blocChiffre;
    block_t blocDechiffre;

    // Lecture de la taille originale en en-tete (8 octets)
    if (fread(&nbOctetsOriginaux, sizeof(uint64_t), 1, entree) != 1) {
        fprintf(stderr, "Erreur : Impossible de lire l'en-tete du fichier chiffre.\n");
        closeFile(entree);
        closeFile(sortie);
        return;
    }

    // Lecture et dechiffrement bloc par bloc (8 octets/bloc chiffre)
    while (fread(&blocChiffre, sizeof(uint64_t), 1, entree) == 1 && octetsEcrits < nbOctetsOriginaux) {
        
        // Déchiffrement du bloc de 64 bits vers un bloc de 4 octets
        dechiffrerBloc(blocChiffre, blocDechiffre, privKey);

        // Calcul du nombre d'octets reels a ecrire pour ce bloc
        uint64_t octetsRestants = nbOctetsOriginaux - octetsEcrits;
        size_t octetsAEcrire;
        if (octetsRestants < 4) {
            octetsAEcrire = (size_t)octetsRestants;
        } else {
            octetsAEcrire = 4;
        }

        // Écriture des octets utiles dans le fichier de sortie
        fwrite(blocDechiffre, sizeof(uint8_t), octetsAEcrire, sortie);
        
        octetsEcrits += octetsAEcrire;
    }

    closeFile(entree);
    closeFile(sortie);

}

/// FONCTIONS A ECRIRE

/*void chiffrement_cle_publique() {
    ///Choisir comment convertir la cle_publique (Base64, Hexadecimal,...) , et la stocker dans un fichier .key
}

void dechiffrement_cle_publique() {}
*/
void sauvegarder_cle_publique_base64(rsaKey_t pubKey, const char *fichierSortie)
{
    char cleTexte[40];

    int tailleTexte = snprintf(cleTexte, sizeof(cleTexte), "%016lx:%016lx", pubKey.E, pubKey.N);

    if (tailleTexte < 0 || tailleTexte >= (int)sizeof(cleTexte)) 
    {
        fprintf(stderr, "Erreur lors de la conversion de la cle publique\n");
        return;
    }

    size_t tailleBase64;

    char *cleBase64 = arrBytesToArrBase64((const uint8_t *)cleTexte, (size_t)tailleTexte, &tailleBase64);

    if (cleBase64 == NULL) 
    {
        fprintf(stderr, "Erreur lors de l'encodage Base64 de la cle publique\n");
        return;
    }

    FILE *sortie = openFile(fichierSortie, "wb");

    if (fwrite(cleBase64, sizeof(char), tailleBase64, sortie) != tailleBase64) 
    {
        fprintf(stderr, "Erreur lors de l'ecriture de la cle publique\n");
    }

    free(cleBase64);
    closeFile(sortie);
}

void charger_cle_publique_base64(const char *fichierEntree, rsaKey_t *pubKey)
{
    FILE *entree = openFile(fichierEntree, "rb");

    fseek(entree, 0, SEEK_END);
    long taille = ftell(entree);
    rewind(entree);

    char *buffer = malloc(taille);

    if (buffer == NULL) 
    {
        perror("Erreur malloc");
        closeFile(entree);
        return;
    }

    if (fread(buffer, 1, taille, entree) != (size_t)taille) 
    {
        fprintf(stderr, "Erreur lors de la lecture de la cle publique\n");
        free(buffer);
        closeFile(entree);
        return;
    }

    closeFile(entree);

    size_t tailleDecodee;

    unsigned char *decode = arrBase64ToArrBytes(buffer, taille, &tailleDecodee);

    free(buffer);

    if (decode == NULL) 
    {
        fprintf(stderr, "Erreur lors du decodage Base64 de la cle publique\n");
        return;
    }

    char cleTexte[40];

    if (tailleDecodee >= sizeof(cleTexte)) 
    {
        fprintf(stderr, "Cle publique invalide\n");
        free(decode);
        return;
    }

    memcpy(cleTexte, decode, tailleDecodee);
    cleTexte[tailleDecodee] = '\0';

    free(decode);

    if (sscanf(cleTexte, "%lx:%lx", &pubKey->E, &pubKey->N) != 2) 
    {
        fprintf(stderr, "Format de cle publique invalide\n");
        return;
    }
}

///

void conversion_binaire_chiffre_vers_base64(const char *fichierEntree, const char *fichierSortie) {
    /// \brief Convertit un fichier binaire chiffre en fichier texte Base64
    FILE* entree = openFile(fichierEntree, "rb");
    FILE* sortie = openFile(fichierSortie, "w");
    
    if (!entree || !sortie) return;

    uint8_t blocBinaire[3];
    char* blocBase64;
    size_t taille_entree, taille_sortie;

    // Lecture par blocs de 3 octets binaires
    while ((taille_entree = fread(blocBinaire, sizeof(uint8_t), 3, entree)) > 0) {
        blocBase64 = base64_encode(blocBinaire, taille_entree, &taille_sortie);

        if (blocBase64 == NULL) {
            fprintf(stderr, "Erreur lors de l'encodage Base64.\n");
            closeFile(entree);
            closeFile(sortie);
            return;
        }

        fwrite(blocBase64, sizeof(char), taille_sortie, sortie);
        free(blocBase64);
    }

    closeFile(entree);
    closeFile(sortie);
}

void conversion_base64_vers_binaire_chiffre(const char *fichierBase64, const char *fichierSortie) {
    /// \brief Convertit un fichier texte Base64 en fichier binaire chiffre
    FILE* entree = openFile(fichierBase64, "r");
    FILE* sortie = openFile(fichierSortie, "wb");

    if (!entree || !sortie) return;

    char blocBase64[4];
    uint8_t* blocChiffre;
    size_t taille_sortie;
    int idx = 0;
    int ch;

    // Lecture caractere par caractere en ignorant les espaces et sauts de ligne (\n, \r)
    while ((ch = fgetc(entree)) != EOF) {
        if (ch == '\n' || ch == '\r' || ch == ' ' || ch == '\t') {
            continue;
        }

        blocBase64[idx++] = (char)ch;

        // Dès qu'on a réuni 4 caractères Base64 valides
        if (idx == 4) {
            blocChiffre = base64_decode(blocBase64, 4, &taille_sortie);

            if (blocChiffre == NULL) {
                fprintf(stderr, "Erreur : Caractere ou bloc Base64 invalide.\n");
                closeFile(entree);
                closeFile(sortie);
                return;
            }

            fwrite(blocChiffre, sizeof(uint8_t), taille_sortie, sortie);
            free(blocChiffre);
            idx = 0;
        }
    }

    // Si le fichier s'arrete au milieu d'un bloc de 4 caractères
    if (idx != 0) {
        fprintf(stderr, "Erreur : Fichier Base64 incomplet ou corrompu (caracteres isoles en fin de fichier).\n");
    }

    closeFile(entree);
    closeFile(sortie);
}
