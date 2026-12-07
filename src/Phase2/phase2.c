#include "phase2.h"

/// 1. Exponentiation modulaire GMP et chiffrement de blocs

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

/// 2. Chiffrement et dechiffrement de fichiers par blocs

int chiffrageBlocFichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t pubKey) {
    /// \brief chiffre un fichier par bloc, en ayant comme 1er bloc en en-tete la taille du fichier a chiffrer
    FILE* entree = fopen(fichierEntree, "rb");
    if (entree == NULL) {
        perror(fichierEntree);
        return 0;
    }
    FILE* sortie = fopen(fichierSortie, "wb");
    if (sortie == NULL) {
        perror(fichierSortie);
        fclose(entree);
        return 0;
    }
    block_t blocLu;
    int cptCaractere = 0;
    uint64_t blocChiffre;

    if (fseek(entree, 0, SEEK_END) != 0) {
        perror(fichierEntree);
        fclose(entree);
        fclose(sortie);
        return 0;
    }

    long position = ftell(entree);
    if (position < 0) {
        perror(fichierEntree);
        fclose(entree);
        fclose(sortie);
        return 0;
    }
    uint64_t nbOctetEntree = (uint64_t)position;

    //Taille du fichier pre-cryption mis en en-tete du fichier crypte.
    int succes = fwrite(&nbOctetEntree, sizeof(uint64_t), 1, sortie) == 1;

    rewind(entree);

    while (succes && (cptCaractere = (int)fread(blocLu, sizeof(uint8_t), 4, entree)) == 4) {
        blocChiffre = chiffrerBloc(blocLu, pubKey);
        succes = fwrite(&blocChiffre, sizeof(uint64_t), 1, sortie) == 1;
    }

    if (ferror(entree)) {
        fprintf(stderr, "Erreur lors de la lecture du fichier '%s'.\n", fichierEntree);
        succes = 0;
    }

    //Remplissage si un block n'est pas rempli
    if (succes && cptCaractere > 0 && cptCaractere < 4) {
        for (;cptCaractere < 4; ++cptCaractere) {
            blocLu[cptCaractere] = 0;
        }
        blocChiffre = chiffrerBloc(blocLu, pubKey);
        succes = fwrite(&blocChiffre, sizeof(uint64_t), 1, sortie) == 1;
    }

    if (fclose(entree) != 0) succes = 0;
    if (fclose(sortie) != 0) succes = 0;

    if (!succes) {
        fprintf(stderr, "Erreur lors du chiffrement vers '%s'.\n", fichierSortie);
    }
    return succes;
}

int dechiffrage_bloc_fichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t privKey) {
    /// \brief dechiffre un fichier par bloc, en ayant comme 1er bloc en en-tete la taille du fichier a dechiffrer
    FILE* entree = fopen(fichierEntree, "rb");
    if (entree == NULL) {
        perror(fichierEntree);
        return 0;
    }

    if (fseek(entree, 0, SEEK_END) != 0) {
        perror(fichierEntree);
        fclose(entree);
        return 0;
    }

    long tailleFichier = ftell(entree);
    if (tailleFichier < (long)sizeof(uint64_t)) {
        fprintf(stderr, "Erreur : fichier chiffre incomplet ou sans en-tete.\n");
        fclose(entree);
        return 0;
    }

    rewind(entree);
    uint64_t nbOctetsOriginaux = 0;
    if (fread(&nbOctetsOriginaux, sizeof(nbOctetsOriginaux), 1, entree) != 1) {
        fprintf(stderr, "Erreur : Impossible de lire l'en-tete du fichier chiffre.\n");
        fclose(entree);
        return 0;
    }

    uint64_t nbBlocs = nbOctetsOriginaux / BLOCK_SIZE +
                       (nbOctetsOriginaux % BLOCK_SIZE != 0);
    if (nbBlocs > (UINT64_MAX - sizeof(uint64_t)) / sizeof(uint64_t)) {
        fprintf(stderr, "Erreur : taille annoncee invalide dans le fichier chiffre.\n");
        fclose(entree);
        return 0;
    }

    uint64_t tailleAttendue = sizeof(uint64_t) + nbBlocs * sizeof(uint64_t);
    if ((uintmax_t)tailleFichier != (uintmax_t)tailleAttendue) {
        fprintf(stderr, "Erreur : nombre de blocs chiffre incorrect.\n");
        fclose(entree);
        return 0;
    }

    FILE* sortie = fopen(fichierSortie, "wb");
    if (sortie == NULL) {
        perror(fichierSortie);
        fclose(entree);
        return 0;
    }

    uint64_t octetsEcrits = 0;
    uint64_t blocChiffre;
    block_t blocDechiffre;

    for (uint64_t i = 0; i < nbBlocs; i++) {
        if (fread(&blocChiffre, sizeof(blocChiffre), 1, entree) != 1) {
            fprintf(stderr, "Erreur : bloc chiffre incomplet.\n");
            fclose(entree);
            fclose(sortie);
            return 0;
        }
        dechiffrerBloc(blocChiffre, blocDechiffre, privKey);

        uint64_t octetsRestants = nbOctetsOriginaux - octetsEcrits;
        size_t octetsAEcrire = octetsRestants < BLOCK_SIZE
            ? (size_t)octetsRestants
            : BLOCK_SIZE;

        if (fwrite(blocDechiffre, sizeof(uint8_t), octetsAEcrire, sortie) != octetsAEcrire) {
            fprintf(stderr, "Erreur : ecriture du fichier dechiffre impossible.\n");
            fclose(entree);
            fclose(sortie);
            return 0;
        }

        octetsEcrits += octetsAEcrire;
    }

    int succes = !ferror(entree);
    if (fclose(entree) != 0) {
        succes = 0;
    }
    if (fclose(sortie) != 0) {
        succes = 0;
    }
    if (!succes) {
        fprintf(stderr, "Erreur lors de la fermeture d'un fichier de dechiffrement.\n");
    }

    return succes;
}

/// 3. Sauvegarde et chargement de cles publiques

int sauvegarder_cle_publique_base64(rsaKey_t pubKey, const char *fichierSortie)
{
    if (fichierSortie == NULL) {
        fprintf(stderr, "Erreur : fichier de sortie requis pour la cle publique.\n");
        return 0;
    }
    char cleTexte[40];

    int tailleTexte = snprintf(cleTexte, sizeof(cleTexte), "%016lx:%016lx", pubKey.E, pubKey.N);

    if (tailleTexte < 0 || tailleTexte >= (int)sizeof(cleTexte))
    {
        fprintf(stderr, "Erreur lors de la conversion de la cle publique\n");
        return 0;
    }

    size_t tailleBase64;

    char *cleBase64 = arrBytesToArrBase64((const uint8_t *)cleTexte, (size_t)tailleTexte, &tailleBase64);

    if (cleBase64 == NULL)
    {
        fprintf(stderr, "Erreur lors de l'encodage Base64 de la cle publique\n");
        return 0;
    }

    FILE *sortie = fopen(fichierSortie, "wb");
    if (sortie == NULL) {
        perror(fichierSortie);
        free(cleBase64);
        return 0;
    }

    int succes = fwrite(cleBase64, sizeof(char), tailleBase64, sortie) == tailleBase64;
    free(cleBase64);
    if (fclose(sortie) != 0) succes = 0;
    if (!succes) fprintf(stderr, "Erreur lors de l'ecriture de la cle publique\n");
    return succes;
}

int charger_cle_publique_base64(const char *fichierEntree, rsaKey_t *pubKey)
{
    if (fichierEntree == NULL || pubKey == NULL) {
        fprintf(stderr, "Erreur : fichier d'entree et cle publique requis.\n");
        return 0;
    }
    FILE *entree = fopen(fichierEntree, "rb");
    if (entree == NULL) {
        perror(fichierEntree);
        return 0;
    }

    if (fseek(entree, 0, SEEK_END) != 0) {
        perror(fichierEntree);
        fclose(entree);
        return 0;
    }
    long taille = ftell(entree);
    if (taille < 0 || fseek(entree, 0, SEEK_SET) != 0) {
        fprintf(stderr, "Erreur : taille du fichier de cle publique invalide.\n");
        fclose(entree);
        return 0;
    }

    char *buffer = malloc((size_t)taille + 1);

    if (buffer == NULL)
    {
        perror("Erreur malloc");
        fclose(entree);
        return 0;
    }

    if (fread(buffer, 1, (size_t)taille, entree) != (size_t)taille || ferror(entree))
    {
        fprintf(stderr, "Erreur lors de la lecture de la cle publique\n");
        free(buffer);
        fclose(entree);
        return 0;
    }

    buffer[taille] = '\0';
    if (fclose(entree) != 0) {
        fprintf(stderr, "Erreur lors de la fermeture du fichier de cle publique.\n");
        free(buffer);
        return 0;
    }

    size_t tailleDecodee = 0;

    unsigned char *decode = arrBase64ToArrBytes(buffer, taille, &tailleDecodee);

    free(buffer);

    if (decode == NULL)
    {
        fprintf(stderr, "Erreur lors du decodage Base64 de la cle publique\n");
        return 0;
    }

    char cleTexte[40];

    if (tailleDecodee >= sizeof(cleTexte))
    {
        fprintf(stderr, "Cle publique invalide\n");
        free(decode);
        return 0;
    }

    memcpy(cleTexte, decode, tailleDecodee);
    cleTexte[tailleDecodee] = '\0';

    free(decode);

    unsigned long exposant, module;
    char caractereSupplementaire;
    if (sscanf(cleTexte, "%lx:%lx%c", &exposant, &module, &caractereSupplementaire) != 2)
    {
        fprintf(stderr, "Format de cle publique invalide\n");
        return 0;
    }
    pubKey->E = exposant;
    pubKey->N = module;
    return 1;
}

/// 4. Conversion des fichiers chiffres et validation du Base64

int conversion_binaire_chiffre_vers_base64(const char *fichierEntree, const char *fichierSortie) {
    /// \brief Convertit un fichier binaire chiffre en fichier texte Base64
    if (fichierEntree == NULL || fichierSortie == NULL) {
        fprintf(stderr, "Erreur : fichiers d'entree et de sortie requis.\n");
        return 0;
    }
    FILE* entree = fopen(fichierEntree, "rb");
    if (entree == NULL) {
        perror(fichierEntree);
        return 0;
    }
    FILE* sortie = fopen(fichierSortie, "w");
    if (sortie == NULL) {
        perror(fichierSortie);
        fclose(entree);
        return 0;
    }

    uint8_t blocBinaire[3];
    char* blocBase64;
    size_t taille_entree, taille_sortie;
    int succes = 1;

    // Lecture par blocs de 3 octets binaires
    while ((taille_entree = fread(blocBinaire, sizeof(uint8_t), 3, entree)) > 0) {
        blocBase64 = base64_encode(blocBinaire, taille_entree, &taille_sortie);

        if (blocBase64 == NULL) {
            fprintf(stderr, "Erreur lors de l'encodage Base64.\n");
            succes = 0;
            break;
        }

        if (fwrite(blocBase64, sizeof(char), taille_sortie, sortie) != taille_sortie) {
            fprintf(stderr, "Erreur lors de l'ecriture du fichier Base64.\n");
            succes = 0;
        }
        free(blocBase64);
        if (!succes) break;
    }

    if (ferror(entree)) {
        fprintf(stderr, "Erreur lors de la lecture du fichier binaire.\n");
        succes = 0;
    }
    if (fclose(entree) != 0) succes = 0;
    if (fclose(sortie) != 0) succes = 0;
    return succes;
}

static int estCaractereBase64(unsigned char caractere) {
    return (caractere >= 'A' && caractere <= 'Z') ||
           (caractere >= 'a' && caractere <= 'z') ||
           (caractere >= '0' && caractere <= '9') ||
           caractere == '+' || caractere == '/';
}

static int base64EstValide(const char *texte, size_t taille) {
    if (taille == 0) {
        return 1;
    }
    if (taille % 4 != 0) {
        return 0;
    }

    for (size_t i = 0; i < taille; i += 4) {
        int dernierBloc = i + 4 == taille;
        if (!estCaractereBase64((unsigned char)texte[i]) ||
            !estCaractereBase64((unsigned char)texte[i + 1])) {
            return 0;
        }

        if (texte[i + 2] == '=') {
            if (!dernierBloc || texte[i + 3] != '=') {
                return 0;
            }
        } else if (!estCaractereBase64((unsigned char)texte[i + 2])) {
            return 0;
        }

        if (texte[i + 3] == '=') {
            if (!dernierBloc) {
                return 0;
            }
        } else if (!estCaractereBase64((unsigned char)texte[i + 3])) {
            return 0;
        }
    }

    return 1;
}

int conversion_base64_vers_binaire_chiffre(const char *fichierBase64, const char *fichierSortie) {
    /// \brief Convertit un fichier texte Base64 en fichier binaire chiffre
    if (fichierBase64 == NULL || fichierSortie == NULL) {
        fprintf(stderr, "Erreur : fichiers Base64 d'entree et de sortie requis.\n");
        return 0;
    }

    FILE *entree = fopen(fichierBase64, "rb");
    if (entree == NULL) {
        perror(fichierBase64);
        return 0;
    }
    if (fseek(entree, 0, SEEK_END) != 0) {
        perror(fichierBase64);
        fclose(entree);
        return 0;
    }

    long tailleFichier = ftell(entree);
    if (tailleFichier < 0 || (uintmax_t)tailleFichier > SIZE_MAX - 1) {
        fprintf(stderr, "Erreur : taille du fichier Base64 invalide.\n");
        fclose(entree);
        return 0;
    }

    rewind(entree);
    size_t tailleLue = (size_t)tailleFichier;
    char *texte = malloc(tailleLue + 1);
    if (texte == NULL) {
        perror("malloc");
        fclose(entree);
        return 0;
    }
    if (fread(texte, 1, tailleLue, entree) != tailleLue || ferror(entree)) {
        fprintf(stderr, "Erreur : lecture du fichier Base64 impossible.\n");
        free(texte);
        fclose(entree);
        return 0;
    }
    if (fclose(entree) != 0) {
        fprintf(stderr, "Erreur lors de la fermeture du fichier Base64.\n");
        free(texte);
        return 0;
    }

    size_t tailleCompacte = 0;
    for (size_t i = 0; i < tailleLue; i++) {
        unsigned char caractere = (unsigned char)texte[i];
        if (!isspace(caractere)) {
            texte[tailleCompacte++] = (char)caractere;
        }
    }
    texte[tailleCompacte] = '\0';

    if (!base64EstValide(texte, tailleCompacte)) {
        fprintf(stderr, "Erreur : fichier Base64 invalide ou incomplet.\n");
        free(texte);
        return 0;
    }

    size_t tailleDecodee = 0;
    unsigned char *decode = NULL;
    if (tailleCompacte > 0) {
        decode = base64_decode(texte, tailleCompacte, &tailleDecodee);
        base64_cleanup();
        if (decode == NULL) {
            fprintf(stderr, "Erreur lors du decodage Base64.\n");
            free(texte);
            return 0;
        }
    }
    free(texte);

    FILE *sortie = fopen(fichierSortie, "wb");
    if (sortie == NULL) {
        perror(fichierSortie);
        free(decode);
        return 0;
    }

    int succes = tailleDecodee == 0 ||
                 fwrite(decode, 1, tailleDecodee, sortie) == tailleDecodee;
    free(decode);
    if (fclose(sortie) != 0) {
        succes = 0;
    }
    if (!succes) {
        fprintf(stderr, "Erreur lors de l'ecriture du fichier binaire.\n");
        return 0;
    }

    return 1;
}
