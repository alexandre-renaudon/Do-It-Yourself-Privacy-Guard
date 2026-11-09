#include "phase3.h"

///Structures de liste chainées pour gérer les clés de l'annuaire

typedef struct cles_s {
    char* keyId;
    char* type;
    keyPair_t paireCle;
    struct cles_s *suivant;
    struct cles_s *precedent;
}cles_t;

typedef struct liste_cles_s {
    cles_t* sentinelle;
    unsigned int nb_elem;
}liste_cles_t;

///Structures de liste chainées pour gérer les contacts dans l'annuaire

typedef struct contact_s {
    char* id;
    char* nom;
    char* prenom;
    char* commentaire;
    liste_cles_t* listeCles;
    struct contact_s* suivant;
    struct contact_s* precedent;
}contact_t;

typedef struct liste_contact_s {
    int nb_contacts;
    contact_t* sentinelle;
}liste_contact_t;


///Fonctions sur les listes des clés de l'annuaire

static liste_cles_t* creerListeCles () {
    liste_cles_t* listeCles = malloc(sizeof(liste_cles_t));
    listeCles->sentinelle = malloc(sizeof(cles_t));
    listeCles->sentinelle->suivant = listeCles->sentinelle->precedent = listeCles->sentinelle;
    listeCles->nb_elem = 0;
    return listeCles;
}

static cles_t* creerCleValeur(char* keyId, char* type,keyPair_t nouvellesCles) {
    cles_t* ajout = malloc(sizeof(cles_t));
    ajout->keyId = malloc(strlen(keyId) + 1);
    ajout->type = malloc(strlen(type) + 1);

    if (ajout->keyId == NULL || ajout->type == NULL) {
        free(ajout->keyId);
        free(ajout->type);
        free(ajout);
        return NULL;
    }

    strcpy(ajout->keyId, keyId);
    strcpy(ajout->type, type);
    ajout->paireCle = nouvellesCles;
    ajout->precedent = NULL;
    ajout->suivant = NULL;
    return ajout;
}

static void libererListeCle(liste_cles_t* listeCle) {
    cles_t* e = listeCle->sentinelle->suivant;

    while (e != listeCle->sentinelle) {
        cles_t* tmp = e->suivant;
        free(e->keyId);
        free(e->type);
        free(e);
        e = tmp;
    }

    free(listeCle->sentinelle);
    free(listeCle);
    listeCle = NULL;
}

///Fonctions sur les listes des contacts

static liste_contact_t* creerListeContacts () {
    liste_contact_t* listeContacts = malloc(sizeof(liste_contact_t));
    listeContacts->sentinelle = malloc(sizeof(contact_t));
    listeContacts->sentinelle->suivant = listeContacts->sentinelle->precedent = listeContacts->sentinelle;
    listeContacts->nb_contacts = 0;
    return listeContacts;
}

static void libererListeContacts(liste_contact_t* listeContacts) {
    contact_t* e = listeContacts->sentinelle->suivant;

    while (e != listeContacts->sentinelle) {
        contact_t* tmp = e->suivant;
        free(e->id);
        free(e->nom);
        free(e->prenom);
        libererListeCle(e->listeCles);
        free(e);
        e = tmp;
    }

    free(listeContacts->sentinelle);
    free(listeContacts);
    listeContacts = NULL;
}


///Fonction affichage de liste de clés d'un contact

static void affichageListeCles(const liste_cles_t* listeCles) {
    for (cles_t *it = listeCles->sentinelle->suivant; it != listeCles->sentinelle; it = it->suivant) {
            fprintf(stdout, "keyid : %s | type : %s\n", it->keyId, it->type);
    }
}

///Fonction sur les commandes user

static void listKeys(const liste_cles_t* listeCles, const char* keyId) {
    if (listeCles->nb_elem == 0) {
        fprintf(stdout, "Aucune clef chargee dans le programme.\n");
        return;
    }

    unsigned int i = 0;

    if (keyId == NULL) {
        affichageListeCles(listeCles);
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    while(i < listeCles->nb_elem && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
        ++i;
    }

    if (i < listeCles->nb_elem)
        fprintf(stdout, "keyid : %s | type : %s\n", it->keyId, it->type);
    else
        fprintf(stdout, "Le keyid : %s n'existe pas\n", keyId);

    return;
}

static void rmkeys(liste_cles_t* listeCles, const char* keyId) {
    if (listeCles->nb_elem == 0) {
        fprintf(stdout, "Aucune clef chargee dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;
    unsigned int i = 0;

    while(i < listeCles->nb_elem && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
        ++i;
    }

    if (i == listeCles->nb_elem) {
        fprintf(stdout, "Le keyid : %s n'existe pas\n", keyId);
    } else {
        it->suivant->precedent = it->precedent;
        it->precedent->suivant = it->suivant;
        free(it);
        --(listeCles->nb_elem);
        fprintf(stdout, "Le keyid : %s a ete supprime de la liste\n", keyId);
    }

}

static void newkeys(liste_cles_t* listeCles, char* keyId, char* type) {
    if (strcmp(type, "crypt") != 0 && strcmp(type, "sign") != 0) {
        fprintf(stdout, "Le type entré est invalide (type souhaités : \"crypt\" ou \"sign\").\n");
        return;
    }

    cles_t *it;
    for(it = listeCles->sentinelle->suivant; it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0; it = it->suivant);

    if (it != listeCles->sentinelle) {
        fprintf(stdout, "L'identificateur : %s existe déjà dans l'annuaire.\n", keyId);
        return;
    }

    keyPair_t nouvellePaireCles;
    genKeysRabin_GMP(&nouvellePaireCles.pubKey, &nouvellePaireCles.privKey, MAX_PRIME);
    cles_t* nouvelleCle = creerCleValeur(keyId, type, nouvellePaireCles);

    if (nouvelleCle == NULL) {
        fprintf(stderr, "Erreur lors de la création de l'entrée d'annuaire.\n ");
        return;
    }

    cles_t* tmp = it->precedent;
    it->precedent = nouvelleCle;
    nouvelleCle->suivant = it;
    nouvelleCle->precedent = tmp;
    tmp->suivant = nouvelleCle;
    ++(listeCles->nb_elem);

    fprintf(stdout, "Valeurs ajoutées à l'annuaire.\n");
}

static void crypt(const char *fileIn, const char *fileOut, const char *keyId, const liste_cles_t* listeCles) {
    /// \brief chiffre un fichier en utilisant la clef publique de la paire associee au keyId (type doit etre "crypt")
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune clé chargée dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    while (it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == listeCles->sentinelle) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "crypt") != 0) {
        fprintf(stderr, "La clef associée au keyid : %s n'est pas de type 'crypt'\n", keyId);
        return;
    }

    chiffrageBlocFichier(fileIn, fileOut, it->paireCle.pubKey);
}

static void uncrypt(const char *fileIn, const char *fileOut, const char *keyId, const liste_cles_t* listeCles) {
    /// \brief dechiffre un fichier en utilisant la clef privee de la paire associee au keyId (type doit être "crypt")
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune clé chargée dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    while (it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == listeCles->sentinelle) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "crypt") != 0) {
        fprintf(stderr, "La clef associée au keyid : %s n'est pas de type 'crypt'\n", keyId);
        return;
    }

    dechiffrage_bloc_fichier(fileIn, fileOut, it->paireCle.privKey);
}

static void bin2b64(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'bin-2b64' : convertit un fichier binaire en fichier Base64
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entrée et de sortie requis.\n");
        return;
    }

    // Appel de votre fonction de conversion
    conversion_binaire_chiffre_vers_base64(fileIn, fileOut);

    fprintf(stdout, "Conversion du fichier binaire '%s' vers Base64 '%s' effectuée.\n", fileIn, fileOut);
}

static void b642bin(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'b64-2bin' : convertit un fichier Base64 en fichier binaire
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entrée et de sortie requis.\n");
        return;
    }

    // Appel de votre fonction de conversion
    conversion_base64_vers_binaire_chiffre(fileIn, fileOut);

    fprintf(stdout, "Conversion du fichier Base64 '%s' vers binaire '%s' effectuée.\n", fileIn, fileOut);
}


///Fonction des commandes sur les contacts

static void listcontacts (liste_contact_t* listeContacts, const char* id, const char* nom) {
    if (listeContacts == NULL || listeContacts->nb_contacts == 0) {
        fprintf(stdout, "Liste des contacts vide.\n");
        return;
    }

    if (id == NULL && nom == NULL) {
        for (contact_t* it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle; it = it->suivant) {
            fprintf(stdout, "id : %s | nom : %s | prenom : %s \nclés : ", it->id, it->nom, it->prenom);
            if (it->listeCles != NULL && it->listeCles->nb_elem != 0) affichageListeCles(it->listeCles);
            else fprintf(stdout, "aucune\n");
        }
        return;
    }

    int i = 0;
    ///On part du principe que s'il n'y a qu'un seul paramètre, ça peut soit être un nom ou un id sans distinction (on fera la recherche sur les 2)
    if (nom == NULL) {

        for (contact_t* it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle; it = it->suivant) {
            if (strcmp(it->id, id) == 0 || strcmp(it->nom, id) == 0) {
                fprintf(stdout, "id : %s | nom : %s | prenom : %s \nclés : ", it->id, it->nom, it->prenom);
                if (it->listeCles != NULL && it->listeCles->nb_elem != 0) affichageListeCles(it->listeCles);
                else fprintf(stdout, "aucune\n");
                ++i;
            }
        }
        if (i == 0) printf("Le contact recherché n'existe pas.\n");
        return;
    }

    for (contact_t* it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle; it = it->suivant) {
        if (strcmp(it->id, id) == 0 || strcmp(it->nom, nom) == 0) {
            fprintf(stdout, "id : %s | nom : %s | prenom : %s \nclés : ", it->id, it->nom, it->prenom);
            if (it->listeCles != NULL && it->listeCles->nb_elem != 0) affichageListeCles(it->listeCles);
            else fprintf(stdout, "aucune\n");
            ++i;
        }
    }
    if (i == 0) printf("Le contact recherché n'existe pas.\n");

}

static void addcontacts (liste_contact_t* listeContacts, char* id) {
    contact_t* it;
    for(it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle && strcmp(it->id, id) != 0; it = it->suivant);
    if (it != listeContacts->sentinelle) {
        fprintf(stdout, "Id de contact déjà existant dans l'annuaire.\n");
        return;
    }

    contact_t* nouveauContact = calloc(1, sizeof(contact_t));
    nouveauContact->id = malloc(strlen(id)+1);
    strcpy(nouveauContact->id, id);
    nouveauContact->listeCles = creerListeCles();
    nouveauContact->nom = malloc(21 * sizeof(char));
    nouveauContact->prenom = malloc(21 * sizeof(char));
    nouveauContact->commentaire = malloc(21 * sizeof(char));

    printf("==========Menu de Saisie==========\n");
    printf("Entrez le nom du contact (20 caractères max): ");
    scanf("%20s", nouveauContact->nom);
    while (getchar() != '\n');

    printf("Entrez le prénom du contact (20 caractères max): ");
    scanf("%20s", nouveauContact->prenom);
    while (getchar() != '\n');

    printf("Ajouter un commentaire (20 caractères max): ");
    scanf("%20s", nouveauContact->prenom);
    while (getchar() != '\n');

    nouveauContact->precedent = listeContacts->sentinelle->precedent;
    nouveauContact->suivant = listeContacts->sentinelle;
    nouveauContact->precedent->suivant = nouveauContact;
    listeContacts->sentinelle->precedent = nouveauContact;
    ++(listeContacts->nb_contacts);
}

static void save(const liste_cles_t *listeCles, const char *fichierSortie)
{
    if (listeCles == NULL)
    {
        fprintf(stderr, "Liste de clefs invalide.\n");
        return;
    }

    FILE *sortie = openFile(fichierSortie, "w");

    cles_t *it = listeCles->sentinelle->suivant;

    while (it != listeCles->sentinelle)
    {
        fprintf(sortie, "%s %s %016lx %016lx %016lx %016lx\n", it->keyId, it->type, it->paireCle.pubKey.E, it->paireCle.pubKey.N, it->paireCle.privKey.E, it->paireCle.privKey.N);
        it = it->suivant;
    }

    closeFile(sortie);

    printf("Sauvegarde effectuee dans '%s'.\n", fichierSortie);
}

static void savepub(const liste_cles_t *listeCles, const char *keyId, const char *fichierSortie)
{
    if (listeCles == NULL || listeCles->nb_elem == 0)
    {
        fprintf(stderr, "Aucune clef chargee dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    while (it != listeCles->sentinelle &&
           strcmp(it->keyId, keyId) != 0)
    {
        it = it->suivant;
    }

    if (it == listeCles->sentinelle)
    {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    sauvegarder_cle_publique_base64(
        it->paireCle.pubKey,
        fichierSortie
    );

    printf("Cle publique '%s' sauvegardee dans '%s'.\n",
           keyId,
           fichierSortie);
}

static void show(const liste_cles_t *listeCles, const char *keyId, const char *option1, const char *option2)
{
    if (listeCles == NULL || listeCles->nb_elem == 0)
    {
        fprintf(stderr, "Aucune clef chargee dans le programme.\n");
        return;
    }

    cles_t *it = listeCles->sentinelle->suivant;

    /* Recherche du keyId */
    while (it != listeCles->sentinelle &&
           strcmp(it->keyId, keyId) != 0)
    {
        it = it->suivant;
    }

    /* Cle inexistante */
    if (it == listeCles->sentinelle)
    {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    /*
     * Sans option :
     * show <keyid>
     * => affiche publique + privee
     */
    if (option1 == NULL)
    {
        printf("KeyId : %s | Type : %s\n", it->keyId, it->type);

        printf("Cle publique : E = %016lx | N = %016lx\n",
               it->paireCle.pubKey.E,
               it->paireCle.pubKey.N);

        printf("Cle privee   : E = %016lx | N = %016lx\n",
               it->paireCle.privKey.E,
               it->paireCle.privKey.N);

        return;
    }

    int afficherPub = 0;
    int afficherPriv = 0;

    /* Première option */
    if (strcmp(option1, "pub") == 0)
    {
        afficherPub = 1;
    }
    else if (strcmp(option1, "priv") == 0)
    {
        afficherPriv = 1;
    }
    else
    {
        fprintf(stderr, "Option invalide : %s\n", option1);
        return;
    }

    /* Deuxième option éventuelle */
    if (option2 != NULL)
    {
        if (strcmp(option2, "pub") == 0)
        {
            afficherPub = 1;
        }
        else if (strcmp(option2, "priv") == 0)
        {
            afficherPriv = 1;
        }
        else
        {
            fprintf(stderr, "Option invalide : %s\n", option2);
            return;
        }
    }

    printf("KeyId : %s | Type : %s\n", it->keyId, it->type);

    if (afficherPub)
    {
        printf("Cle publique : E = %016lx | N = %016lx\n",
               it->paireCle.pubKey.E,
               it->paireCle.pubKey.N);
    }

    if (afficherPriv)
    {
        printf("Cle privee   : E = %016lx | N = %016lx\n",
               it->paireCle.privKey.E,
               it->paireCle.privKey.N);
    }
}

static void load(liste_cles_t *listeCles, const char *fichierEntree)
{
    if (listeCles == NULL)
    {
        fprintf(stderr, "Liste de clefs invalide.\n");
        return;
    }
    
    FILE *entree = openFile(fichierEntree, "r");

    char keyId[100];
    char type[20];

    uint64_t pubE;
    uint64_t pubN;
    uint64_t privE;
    uint64_t privN;

    while (fscanf(entree, "%99s %19s %lx %lx %lx %lx", keyId, type, &pubE, &pubN, &privE, &privN) == 6)
    {
        cles_t *nouvelleCle = malloc(sizeof(cles_t));

        if (nouvelleCle == NULL)
        {
            fprintf(stderr, "Erreur malloc lors du chargement des clefs.\n");
            closeFile(entree);
            return;
        }

        nouvelleCle->keyId = malloc(strlen(keyId) + 1);
        nouvelleCle->type = malloc(strlen(type) + 1);

        if (nouvelleCle->keyId == NULL || nouvelleCle->type == NULL)
        {
            fprintf(stderr, "Erreur malloc lors du chargement des clefs.\n");

            free(nouvelleCle->keyId);
            free(nouvelleCle->type);
            free(nouvelleCle);

            closeFile(entree);
            return;
        }

        strcpy(nouvelleCle->keyId, keyId);
        strcpy(nouvelleCle->type, type);

        nouvelleCle->paireCle.pubKey.E = pubE;
        nouvelleCle->paireCle.pubKey.N = pubN;

        nouvelleCle->paireCle.privKey.E = privE;
        nouvelleCle->paireCle.privKey.N = privN;

        /* Ajout à la fin de la liste */
        nouvelleCle->precedent = listeCles->sentinelle->precedent;
        nouvelleCle->suivant = listeCles->sentinelle;

        listeCles->sentinelle->precedent->suivant = nouvelleCle;
        listeCles->sentinelle->precedent = nouvelleCle;

        listeCles->nb_elem++;
    }

    closeFile(entree);

    printf("Chargement effectue depuis '%s'.\n", fichierEntree);
}

///Fonction principale de l'interprète

void interprete() {
    char entree_usr [200];
    char* tab_args[4];
    char* arg;
    int taille;
    liste_cles_t* listeCles = creerListeCles();
    liste_contact_t* listeContacts = creerListeContacts();

    do {
        taille = 0;
        printf("IT> ");

        //Récupération de l'entrée utilisateur
        fgets(entree_usr, 200, stdin);
        char* position_newline = strchr(entree_usr, '\n');
        if (position_newline != NULL)
            *position_newline = '\0';
        else
            while(getchar() != '\n' );

        //Séparation de l'entrée en commande arg arg ...
        arg = strtok(entree_usr, " ");
        while (arg!= NULL && taille < 4) {
            tab_args[taille] = arg;
            taille ++;
            arg = strtok(NULL, " ");
        }

        //Connexion des commandes avec les différentes fonctions
        if ((taille == 1 || taille == 2) && strcmp(tab_args[0], "listkeys") == 0) {
            if (taille == 1) listKeys(listeCles, NULL);
            else listKeys(listeCles, tab_args[1]);
        }
        else if (taille == 2 && strcmp(tab_args[0], "rmkeys") == 0) rmkeys(listeCles, tab_args[1]);
        else if (taille == 3 && strcmp(tab_args[0], "newkeys") == 0) newkeys(listeCles, tab_args[1], tab_args[2]);
        else if (taille == 4 && strcmp(tab_args[0], "crypt") == 0) {
            crypt(tab_args[1], tab_args[2], tab_args[3], listeCles);
        } else if (taille == 4 && strcmp(tab_args[0], "uncrypt") == 0) {
            uncrypt(tab_args[1], tab_args[2], tab_args[3], listeCles);
        } else if (taille == 3 && strcmp(tab_args[0], "bin-2b64") == 0) {
            bin2b64(tab_args[1], tab_args[2]);
        } else if (taille == 3 && strcmp(tab_args[0], "b64-2bin") == 0) {
            b642bin(tab_args[1], tab_args[2]);
        } else if (taille > 0 && taille < 4 && strcmp(tab_args[0], "listcontacts") == 0) {
            if (taille == 1) listcontacts(listeContacts, NULL, NULL);
            else if (taille == 2) listcontacts(listeContacts, tab_args[1], NULL);
            else listcontacts(listeContacts, tab_args[1], tab_args[2]);
        } else if (taille == 2 && strcmp(tab_args[0], "addcontact") == 0) addcontacts(listeContacts, tab_args[1]);
            else if ((taille == 1 || taille == 2) && strcmp(tab_args[0], "save") == 0) {
            if (taille == 1) save(listeCles, "cles.save");
            else save(listeCles, tab_args[1]);
        } else if (taille == 3 && strcmp(tab_args[0], "savepub") == 0) {
            savepub(listeCles, tab_args[1], tab_args[2]);
        } else if ((taille == 1 || taille == 2) && strcmp(tab_args[0], "load") == 0) {
            if (taille == 1) load(listeCles, "cles.save");
            else load(listeCles, tab_args[1]);
        } else if ((taille >= 2 && taille <= 4) && strcmp(tab_args[0], "show") == 0) {
            if (taille == 2) show(listeCles, tab_args[1], NULL, NULL);
            else if (taille == 3) show(listeCles, tab_args[1], tab_args[2], NULL);
            else show(listeCles, tab_args[1], tab_args[2], tab_args[3]);
        } else if (strcmp(tab_args[0], "quit") != 0) {
            fprintf(stderr, "Commande invalide\n");
        }
    } while (taille == 0 || strcmp(tab_args[0], "quit") != 0);

    printf("Fermeture du programme...\n");

    libererListeCle(listeCles);
    libererListeContacts(listeContacts);
}

