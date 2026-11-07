#include "phase2.h"

void puissance_mod_n_gmp(mpz_t res, uint64_t a, uint64_t e, uint64_t n) {

    mpz_t base, mod;
    mpz_inits(base, mod, NULL);

    mpz_set_ui(base, a);
    mpz_set_ui(mod, n);

    mpz_powm_ui(res, base, e, mod);

    //Libération mémoire variables mpz allouées dans la fct
    mpz_clears(base, mod, NULL);
}

uint64_t chiffrerBloc(uint8_t *bloc, rsaKey_t pubKey) {
    mpz_t blocChiffre;
    mpz_init(blocChiffre);

    uint32_t blocInt = convert_4byte2int(bloc);
    assert(pubkey.N > blocInt); // Si inférieur ou égal => Perte de la valeur chiffrée
    puissance_mod_n_gmp(blocChiffre, blocInt, pubKey.E, pubKey.N);

    uint64_t intChiffre = mpz_get_ui(blocChiffre);
    //Ok tant que N <= uint64_t (Donc devrait commencer à déconner lorsque max_prime dépasse 2^32 lors de la génération de clés)

    mpz_clear(blocChiffre);

    return intChiffre;
}

void dechiffrerBloc(uint64_t intChiffre, uint8_t *blocDechiffre, rsaKey_t privKey) {
    mpz_t intDechiffre;
    mpz_init(intDechiffre);

    puissance_mod_n_gmp(intDechiffre, intChiffre, privKey.E, privKey.N);
    //Puisqu'on a entré un uint32 dans chiffreBloc, lors du déchiffrage on devrait également se retrouver avec uint32
    uint32_t blocInt = mpz_get_ui(intDechiffre);

    convertInt2uchar(blocInt, blocDechiffre);

    mpz_clear(intDechiffre);
}

void chiffrageBlocFichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t pubKey) {
    /// \brief chiffre un fichier par bloc, en ayant comme 1er bloc en en-tête la taille du fichier à chiffrer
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

    //Taille du fichier pré-cryption mis en en-tête du fichier crypté.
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

    ///N.B : Ne pas oublier de faire la vérification d'erreurs pour les fread fwrite + peut etre transformer la fonction en int pour ne pas exit
    ///s'il y a erreur de position par ex

}

/// FONCTIONS A ECRIRE

/*void dechiffrage_bloc_fichier (const char *fichierEntree, const char *fichierSortie, rsaKey_t privKey) {

}

void chiffrement_cle_publique() {
    ///Choisir comment convertir la cle_publique (Base64, Hexadécimal,...) , et la stocker dans un fichier .key
}

void dechiffrement_cle_publique() {}

void conversion_chiffre_vers_base64(const char *fichierChiffre, const char *fichierBase64) {

}*/

///

void conversion_base64_vers_chiffre(const char *fichierBase64, const char *fichierChiffre) { /// A tester
    /// \brief converti un fichier écrit en base64 en fichier binaire chiffré
    FILE* entree = openFile(fichierBase64, "r");
    FILE* sortie = openFile(fichierChiffre, "wb");
    char blocBase64[4];
    uint8_t* blocChiffre;
    size_t taille_entree, taille_sortie;

    while ((taille_entree = fread(blocBase64, sizeof(char), 4, entree)) == 4) {
        blocChiffre = base64_decode(blocBase64, taille_entree, &taille_sortie);

        if (blocChiffre == NULL) {
        ///Voir si pas mieux de retourner int plutôt que faire un exit (Pas nécessaire d'arrêter le prgm juste pour une erreur de déchiffrement)
            fprintf(stderr, "Erreur lors du décodage de la base64\n");
            closeFile(entree);
            closeFile(sortie);
            exit(6);
        }

        fwrite(blocChiffre, sizeof(uint8_t), taille_sortie, sortie);
        free(blocChiffre);
    }

    if (taille_entree != 0 || !feof(entree)) {
        fprintf(stderr, "Fin du fichier non atteinte, décodage de la base64 non complet\n");
        closeFile(entree);
        closeFile(sortie);
        exit(7);
    }

    closeFile(entree);
    closeFile(sortie);
}
