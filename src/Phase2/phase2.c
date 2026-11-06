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

//Retourne le nombre d'octet lu dans le fichier d'entrée, valeur nécessaire lorsqu'un fichier à un nombre d'octet non divisible par 4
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
        exit(4);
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
