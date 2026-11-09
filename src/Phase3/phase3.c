#include "phase3.h"

///Structures de liste chainees pour gerer les cles de l'annuaire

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

///Structures de liste chainees pour gerer les contacts dans l'annuaire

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


/// 1. Structures et listes chaînées pour les clés

static liste_cles_t* creerListeCles () {
    /// \brief Cree et initialise une liste chainee de cles avec une cellule sentinelle
    liste_cles_t* listeCles = malloc(sizeof(liste_cles_t));
    listeCles->sentinelle = malloc(sizeof(cles_t));
    listeCles->sentinelle->suivant = listeCles->sentinelle->precedent = listeCles->sentinelle;
    listeCles->nb_elem = 0;
    return listeCles;
}

static cles_t* creerCleValeur(char* keyId, char* type,keyPair_t nouvellesCles) {
    /// \brief Alloue et initialise un nouveau maillon de cle avec son identifiant, son type et sa paire de cles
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
    /// \brief Libere toute la mémoire allouee pour une liste chainee de cles et sa sentinelle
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

static void affichageListeCles(const liste_cles_t* listeCles) {
    /// \brief Affiche sur la sortie standard l'ensemble des keyid et des types contenus dans une liste de cles
    for (cles_t *it = listeCles->sentinelle->suivant; it != listeCles->sentinelle; it = it->suivant) {
            fprintf(stdout, "keyid : %s | type : %s\n", it->keyId, it->type);
    }
}



/// 2. Structures et listes chaînées pour les contacts


static liste_contact_t* creerListeContacts () {
    /// \brief Cree et initialise une liste chainee de contacts avec une cellule sentinelle
    liste_contact_t* listeContacts = malloc(sizeof(liste_contact_t));
    listeContacts->sentinelle = malloc(sizeof(contact_t));
    listeContacts->sentinelle->suivant = listeContacts->sentinelle->precedent = listeContacts->sentinelle;
    listeContacts->nb_contacts = 0;
    return listeContacts;
}

static void libererListeContacts(liste_contact_t* listeContacts) {
    /// \brief Libere la mémoire de tous les contacts de la liste, de leurs cles associees et de la sentinelle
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

/// 3. Fonctions utilitaires de recherche

static cles_t* trouverCle(const liste_cles_t* listeCles, const liste_contact_t* listeContacts, const char* cheminClef) {
    /// \brief Cherche une cle soit dans la liste globale (si pas de '/'), soit dans la liste d'un contact (ex: "idcontact/keyid")
    if (cheminClef == NULL) return NULL;

    // Verifier si le chemin contient un '/'
    char *slashPos = strchr(cheminClef, '/');

    if (slashPos == NULL) {
        // Cas 1 : Cle globale de l'utilisateur
        if (listeCles == NULL || listeCles->nb_elem == 0) return NULL;

        cles_t *it = listeCles->sentinelle->suivant;
        while (it != listeCles->sentinelle) {
            if (strcmp(it->keyId, cheminClef) == 0) {
                return it; // Cle trouvee !
            }
            it = it->suivant;
        }
        return NULL; // Non trouvee
    } 
    else {
        // Cas 2 : Cle associee a un contact (ex: "jeannot/boulot")
        if (listeContacts == NULL || listeContacts->nb_contacts == 0) return NULL;

        // Extraire l'ID du contact (ce qui precede le '/')
        size_t idLen = slashPos - cheminClef;
        char idContact[100];
        if (idLen >= sizeof(idContact)) return NULL;
        
        strncpy(idContact, cheminClef, idLen);
        idContact[idLen] = '\0';

        // Nom de la cle (ce qui suit le '/')
        const char *keyId = slashPos + 1;

        // Recherche du contact
        contact_t *cIt = listeContacts->sentinelle->suivant;
        while (cIt != listeContacts->sentinelle) {
            if (strcmp(cIt->id, idContact) == 0 || strcmp(cIt->nom, idContact) == 0) {
                break;
            }
            cIt = cIt->suivant;
        }

        if (cIt == listeContacts->sentinelle || cIt->listeCles == NULL) {
            return NULL; // Contact non trouve
        }

        // Recherche de la cle chez ce contact
        cles_t *kIt = cIt->listeCles->sentinelle->suivant;
        while (kIt != cIt->listeCles->sentinelle) {
            if (strcmp(kIt->keyId, keyId) == 0) {
                return kIt; // Cle du contact trouvee
            }
            kIt = kIt->suivant;
        }

        return NULL; // Cle non trouvee chez ce contact
    }
}

/// 4. Commandes de gestion des clés (locales)


static void listKeys(const liste_cles_t* listeCles, const char* keyId) {
    /// \brief Commande 'listkeys' : affiche l'ensemble des cles ou les détails d'une cle specifique via son keyid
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

static void newkeys(liste_cles_t* listeCles, char* keyId, char* type) {
    /// \brief Commande 'newkeys' : genere une nouvelle paire de cles Rabin-GMP et l'ajoute a la liste globale des cles
    if (strcmp(type, "crypt") != 0 && strcmp(type, "sign") != 0) {
        fprintf(stdout, "Le type entre est invalide (type souhaites : \"crypt\" ou \"sign\").\n");
        return;
    }

    cles_t *it;
    for(it = listeCles->sentinelle->suivant; it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0; it = it->suivant);

    if (it != listeCles->sentinelle) {
        fprintf(stdout, "L'identificateur : %s existe deja dans l'annuaire.\n", keyId);
        return;
    }

    keyPair_t nouvellePaireCles;
    genKeysRabin_GMP(&nouvellePaireCles.pubKey, &nouvellePaireCles.privKey, MAX_PRIME);
    cles_t* nouvelleCle = creerCleValeur(keyId, type, nouvellePaireCles);

    if (nouvelleCle == NULL) {
        fprintf(stderr, "Erreur lors de la creation de l'entree d'annuaire.\n ");
        return;
    }

    cles_t* tmp = it->precedent;
    it->precedent = nouvelleCle;
    nouvelleCle->suivant = it;
    nouvelleCle->precedent = tmp;
    tmp->suivant = nouvelleCle;
    ++(listeCles->nb_elem);

    fprintf(stdout, "Valeurs ajoutees a l'annuaire.\n");
}

static void rmkeys(liste_cles_t* listeCles, liste_contact_t* listeContacts, const char* keyId) {
    /// \brief Commande 'rmkeys' : supprime une cle de la liste globale ou de la liste d'un contact via la syntaxe "idcontact/keyid"
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stdout, "Aucune clef chargee dans le programme.\n");
        return;
    }

    if (keyId == NULL) return;

    char *slashPos = strchr(keyId, '/');

    if (slashPos == NULL) {
        // Supprimer dans la liste globale des cles
        cles_t *it = listeCles->sentinelle->suivant;
        unsigned int i = 0;

        while (i < listeCles->nb_elem && strcmp(it->keyId, keyId) != 0) {
            it = it->suivant;
            ++i;
        }

        if (i == listeCles->nb_elem) {
            fprintf(stdout, "Le keyid : %s n'existe pas\n", keyId);
        } else {
            it->suivant->precedent = it->precedent;
            it->precedent->suivant = it->suivant;
            free(it->keyId);
            free(it->type);
            free(it);
            --(listeCles->nb_elem);
            fprintf(stdout, "Le keyid : %s a ete supprime de la liste\n", keyId);
        }
    } 
    else {
        // Supprimer une cle associee a un contact (ex: "jeannot/boulot")
        size_t idLen = slashPos - keyId;
        char idContact[100];
        if (idLen >= sizeof(idContact)) return;

        strncpy(idContact, keyId, idLen);
        idContact[idLen] = '\0';
        const char *nomClef = slashPos + 1;

        if (listeContacts == NULL || listeContacts->nb_contacts == 0) {
            fprintf(stderr, "Le contact '%s' n'existe pas.\n", idContact);
            return;
        }

        contact_t *cIt = listeContacts->sentinelle->suivant;
        while (cIt != listeContacts->sentinelle && strcmp(cIt->id, idContact) != 0 && strcmp(cIt->nom, idContact) != 0) {
            cIt = cIt->suivant;
        }

        if (cIt == listeContacts->sentinelle) {
            fprintf(stderr, "Le contact '%s' n'existe pas.\n", idContact);
            return;
        }

        liste_cles_t *lCles = cIt->listeCles;
        if (lCles == NULL || lCles->nb_elem == 0) {
            fprintf(stderr, "La cle '%s' n'existe pas pour le contact '%s'.\n", nomClef, idContact);
            return;
        }

        cles_t *kIt = lCles->sentinelle->suivant;
        while (kIt != lCles->sentinelle && strcmp(kIt->keyId, nomClef) != 0) {
            kIt = kIt->suivant;
        }

        if (kIt == lCles->sentinelle) {
            fprintf(stderr, "La cle '%s' n'existe pas pour le contact '%s'.\n", nomClef, idContact);
        } else {
            kIt->suivant->precedent = kIt->precedent;
            kIt->precedent->suivant = kIt->precedent;
            free(kIt->keyId);
            free(kIt->type);
            free(kIt);
            --(lCles->nb_elem);
            fprintf(stdout, "La cle '%s' du contact '%s' a ete supprimee.\n", nomClef, idContact);
        }
    }
}

static void show(const liste_cles_t *listeCles, const liste_contact_t* listeContacts, 
                 const char *keyId, const char *option1, const char *option2) {
    /// \brief Commande 'show' : affiche les composantes de la cle publique et/ou privee d'un keyId globale ou d'un contact
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune clef chargee dans le programme.\n");
        return;
    }

    /* Recherche du keyId (dans liste locale ou contact) */
    cles_t *it = trouverCle(listeCles, listeContacts, keyId);

    /* Cle inexistante */
    if (it == NULL) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    /* Sans option : show <keyid> => affiche publique + privee */
    if (option1 == NULL) {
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

    /* Premiere option */
    if (strcmp(option1, "pub") == 0) {
        afficherPub = 1;
    } else if (strcmp(option1, "priv") == 0) {
        afficherPriv = 1;
    } else {
        fprintf(stderr, "Option invalide : %s\n", option1);
        return;
    }

    /* Deuxieme option eventuelle */
    if (option2 != NULL) {
        if (strcmp(option2, "pub") == 0) {
            afficherPub = 1;
        } else if (strcmp(option2, "priv") == 0) {
            afficherPriv = 1;
        } else {
            fprintf(stderr, "Option invalide : %s\n", option2);
            return;
        }
    }

    printf("KeyId : %s | Type : %s\n", it->keyId, it->type);

    if (afficherPub) {
        printf("Cle publique : E = %016lx | N = %016lx\n",
               it->paireCle.pubKey.E,
               it->paireCle.pubKey.N);
    }

    if (afficherPriv) {
        printf("Cle privee   : E = %016lx | N = %016lx\n",
               it->paireCle.privKey.E,
               it->paireCle.privKey.N);
    }
}



/// 5. Commandes de chiffrement et de conversion Base64



static void crypt(const char *fileIn, const char *fileOut, const char *keyId, 
                  const liste_cles_t* listeCles, const liste_contact_t* listeContacts) {
    /// \brief chiffre un fichier en utilisant la clef publique de la paire associee au keyId (type doit etre "crypt")
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune cle chargee dans le programme.\n");
        return;
    }

    cles_t *it = trouverCle(listeCles, listeContacts, keyId);

    if (it == NULL) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "crypt") != 0) {
        fprintf(stderr, "La clef associee au keyid : %s n'est pas de type 'crypt'\n", keyId);
        return;
    }

    chiffrageBlocFichier(fileIn, fileOut, it->paireCle.pubKey);
}

static void uncrypt(const char *fileIn, const char *fileOut, const char *keyId, 
                    const liste_cles_t* listeCles, const liste_contact_t* listeContacts) {
    /// \brief dechiffre un fichier en utilisant la clef privee de la paire associee au keyId (type doit etre "crypt")
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune cle chargee dans le programme.\n");
        return;
    }

    cles_t *it = trouverCle(listeCles, listeContacts, keyId);

    if (it == NULL) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (strcmp(it->type, "crypt") != 0) {
        fprintf(stderr, "La clef associee au keyid : %s n'est pas de type 'crypt'\n", keyId);
        return;
    }

    dechiffrage_bloc_fichier(fileIn, fileOut, it->paireCle.privKey);
}

static void bin2b64(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'bin-2b64' : convertit un fichier binaire en fichier Base64
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entree et de sortie requis.\n");
        return;
    }

    // Appel de votre fonction de conversion
    conversion_binaire_chiffre_vers_base64(fileIn, fileOut);

    fprintf(stdout, "Conversion du fichier binaire '%s' vers Base64 '%s' effectuee.\n", fileIn, fileOut);
}

static void b642bin(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'b64-2bin' : convertit un fichier Base64 en fichier binaire
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entree et de sortie requis.\n");
        return;
    }

    // Appel de votre fonction de conversion
    conversion_base64_vers_binaire_chiffre(fileIn, fileOut);

    fprintf(stdout, "Conversion du fichier Base64 '%s' vers binaire '%s' effectuee.\n", fileIn, fileOut);
}

/* commande help */

static void help(void) {
  
    printf("Legende : <argument> = obligatoire | [argument] = optionnel | a|b = l'un ou l'autre\n");
    printf("          idcontact/idclef = clef d'un contact (ex : jeannot/boulot)\n\n");

    printf("--- Clefs de l'utilisateur ---\n");
    printf("listkeys [keyid]                              : affiche toutes les clefs (id et type) ou seulement celle demandee\n");
    printf("newkeys <keyid> <crypt|sign>                  : cree une nouvelle paire de clefs aleatoires\n");
    printf("rmkeys <keyid|idcontact/idclef>               : supprime une clef (ou une seule clef d'un contact)\n");
    printf("show <keyid|idcontact/idclef> [pub] [priv]    : affiche les clefs en hexadecimal\n");
    printf("save [fileOut]                                : sauvegarde clefs et contacts (par defaut : cles.save)\n");
    printf("load [fileIn]                                 : charge un fichier de sauvegarde (par defaut : cles.save)\n");
    printf("savepub <keyid|idcontact/idclef> <fileOut>    : sauvegarde la clef publique en base 64\n\n");

    printf("--- Chiffrement et conversion ---\n");
    printf("crypt <fileIn> <fileOut> <keyid|idcontact/idclef> : chiffre un fichier avec la clef publique (type crypt)\n");
    printf("uncrypt <fileIn> <fileOut> <keyid|idcontact/idclef> : dechiffre un fichier avec la clef privee (type crypt)\n");
    printf("bin-2b64 <fileIn> <fileOut>                   : convertit un fichier binaire en base 64\n");
    printf("b64-2bin <fileIn> <fileOut>                   : convertit un fichier base 64 en binaire\n\n");

    printf("--- Signature et certification ---\n");
    printf("signtext <fileIn> <keyid> <fileOut>           : signe un fichier avec la clef privee (type sign), resultat en base 64\n");
    printf("verifysign <fileIn> <fileSign> <keyid>        : verifie la signature d'un fichier avec la clef publique (type sign)\n");
    printf("certify <id>                                  : genere une requete de certification (<id>_req.cert)\n");
    printf("revoke <id>                                   : genere une requete de revocation (<id>_req.revoke)\n\n");

    printf("--- Contacts ---\n");
    printf("listcontacts [idcontact] [nom]                : liste les contacts et leurs clefs (ou celui demande)\n");
    printf("addcontact <id>                               : ajoute un contact (menu de saisie)\n");
    printf("modifycontact <id>                            : modifie le nom, le prenom ou le commentaire d'un contact\n");
    printf("addkeys <id|nom>                              : ajoute une paire de clefs a un contact (keyid et type demandes ensuite)\n");
    printf("rmcontact <id>                                : supprime un contact et toutes ses clefs\n\n");

    printf("--- Autres ---\n");
    printf("help                                          : affiche cette aide\n");
    printf("quit                                          : quitte l'interprete\n");
}

/// 6. Commandes de signature électronique

static void signtext(const char *fileIn, const char *keyId, const char *fileOut, const liste_cles_t* listeCles) {
    /// \brief Signe un fichier texte avec la clef privee de type "sign" et enregistre en Base64
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Erreur : Aucune cle chargee dans le programme.\n");
        return;
    }

    // Recherche de la cle dans la liste
    cles_t *it = listeCles->sentinelle->suivant;
    while (it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == listeCles->sentinelle) {
        fprintf(stderr, "Erreur : Le keyid '%s' n'existe pas.\n", keyId);
        return;
    }

    // Verification du type de cle
    if (strcmp(it->type, "sign") != 0) {
        fprintf(stderr, "Erreur : La cle '%s' n'est pas de type 'sign' (type actuel : %s).\n", keyId, it->type);
        return;
    }

    // Fichier temporaire pour stocker la signature binaire avant encodage Base64
    const char *fichierTempBin = "temp_signature.bin";

    // Signature du fichier par bloc avec la CLe PRIVeE
    // (Utilise votre fonction d'origine pour chiffrer avec la clef privee)
    chiffrageBlocFichier(fileIn, fichierTempBin, it->paireCle.privKey);

    // Conversion du fichier binaire signe vers le fichier de sortie en Base64
    conversion_binaire_chiffre_vers_base64(fichierTempBin, fileOut);

    // Supprimer le fichier binaire temporaire
    remove(fichierTempBin);

    fprintf(stdout, "Fichier '%s' signe avec succes. Signature sauvegardee dans '%s' (Base64).\n", fileIn, fileOut);
}

static void verifysign(const char *fileIn, const char *fileSign, const char *keyId, const liste_cles_t* listeCles) {
    /// \brief Verifie la signature en Base64 d'un fichier avec la cle publique de type "sign"
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Erreur : Aucune cle chargee dans le programme.\n");
        return;
    }

    // Recherche de la cle dans la liste
    cles_t *it = listeCles->sentinelle->suivant;
    while (it != listeCles->sentinelle && strcmp(it->keyId, keyId) != 0) {
        it = it->suivant;
    }

    if (it == listeCles->sentinelle) {
        fprintf(stderr, "Erreur : Le keyid '%s' n'existe pas.\n", keyId);
        return;
    }

    // Verification du type de cle
    if (strcmp(it->type, "sign") != 0) {
        fprintf(stderr, "Erreur : La cle '%s' n'est pas de type 'sign'.\n", keyId);
        return;
    }

    // Fichier temporaire pour recevoir la signature decodee (binaire) et le texte reconstruit
    const char *fichierTempBin = "temp_sign_decoded.bin";
    const char *fichierTempRestitue = "temp_restitue.txt";

    // Decodage de la signature Base64 vers du binaire
    conversion_base64_vers_binaire_chiffre(fileSign, fichierTempBin);

    // Dechiffrement/Verification de la signature binaire avec la CLe PUBLIQUE
    dechiffrage_bloc_fichier(fichierTempBin, fichierTempRestitue, it->paireCle.pubKey);

    // Comparaison du fichier d'origine (fileIn) et du fichier restitue (fichierTempRestitue)
    FILE *fOrig = openFile(fileIn, "rb");
    FILE *fRest = openFile(fichierTempRestitue, "rb");

    int valide = 1;
    if (fOrig == NULL || fRest == NULL) {
        valide = 0;
    } else {
        int c1, c2;
        do {
            c1 = fgetc(fOrig);
            c2 = fgetc(fRest);
            if (c1 != c2) {
                valide = 0;
                break;
            }
        } while (c1 != EOF && c2 != EOF);
    }

    if (fOrig) closeFile(fOrig);
    if (fRest) closeFile(fRest);

    // Nettoyage des fichiers temporaires
    remove(fichierTempBin);
    remove(fichierTempRestitue);

    // Affichage du resultat
    if (valide) {
        fprintf(stdout, "OK : La signature est VALIDE pour le fichier '%s'.\n", fileIn);
    } else {
        fprintf(stderr, "ECHEC : La signature est INVALIDE ou le fichier a ete altere.\n");
    }
}



/// 7. Commandes sur l'annuaire des contacts



static void listcontacts (liste_contact_t* listeContacts, const char* id, const char* nom) {
    /// \brief Commande 'listcontacts' : affiche la liste des contacts de l'annuaire avec filtres optionnels par id ou par nom
    if (listeContacts == NULL || listeContacts->nb_contacts == 0) {
        fprintf(stdout, "Liste des contacts vide.\n");
        return;
    }

    if (id == NULL && nom == NULL) {
        for (contact_t* it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle; it = it->suivant) {
            fprintf(stdout, "id : %s | nom : %s | prenom : %s \ncles : ", it->id, it->nom, it->prenom);
            if (it->listeCles != NULL && it->listeCles->nb_elem != 0)
                affichageListeCles(it->listeCles);
            else fprintf(stdout, "aucune\n");
        }
        return;
    }

    int i = 0;
    ///On part du principe que s'il n'y a qu'un seul parametre, ça peut soit etre un nom ou un id sans distinction (on fera la recherche sur les 2)
    if (nom == NULL) {

        for (contact_t* it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle; it = it->suivant) {
            if (strcmp(it->id, id) == 0 || strcmp(it->nom, id) == 0) {
                fprintf(stdout, "id : %s | nom : %s | prenom : %s \ncles : ", it->id, it->nom, it->prenom);
                if (it->listeCles != NULL && it->listeCles->nb_elem != 0) affichageListeCles(it->listeCles);
                else fprintf(stdout, "aucune\n");
                ++i;
            }
        }
        if (i == 0) printf("Le contact recherche n'existe pas.\n");
        return;
    }

    for (contact_t* it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle; it = it->suivant) {
        if (strcmp(it->id, id) == 0 || strcmp(it->nom, nom) == 0) {
            fprintf(stdout, "id : %s | nom : %s | prenom : %s \ncles : ", it->id, it->nom, it->prenom);
            if (it->listeCles != NULL && it->listeCles->nb_elem != 0) affichageListeCles(it->listeCles);
            else fprintf(stdout, "aucune\n");
            ++i;
        }
    }
    if (i == 0) printf("Le contact recherche n'existe pas.\n");

}

static void addcontacts (liste_contact_t* listeContacts, char* id) {
    /// \brief Commande 'addcontact' : ajoute un nouveau contact dans l'annuaire et ouvre un menu de saisie pour ses informations
    contact_t* it;
    for(it = listeContacts->sentinelle->suivant; it != listeContacts->sentinelle && strcmp(it->id, id) != 0; it = it->suivant);
    if (it != listeContacts->sentinelle) {
        fprintf(stdout, "Id de contact deja existant dans l'annuaire.\n");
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
    printf("Entrez le nom du contact (20 caracteres max): ");
    scanf("%20s", nouveauContact->nom);
    while (getchar() != '\n');

    printf("Entrez le prenom du contact (20 caracteres max): ");
    scanf("%20s", nouveauContact->prenom);
    while (getchar() != '\n');

    printf("Ajouter un commentaire (20 caracteres max): ");
    scanf("%20s", nouveauContact->commentaire);
    while (getchar() != '\n');

    nouveauContact->precedent = listeContacts->sentinelle->precedent;
    nouveauContact->suivant = listeContacts->sentinelle;
    nouveauContact->precedent->suivant = nouveauContact;
    listeContacts->sentinelle->precedent = nouveauContact;
    ++(listeContacts->nb_contacts);
}

static void modifycontact(liste_contact_t *listeContacts, const char *id) {
    /// \brief Propose un menu interactif pour modifier les informations d'un contact
    if (listeContacts == NULL || listeContacts->nb_contacts == 0) {
        fprintf(stderr, "Erreur : La liste des contacts est vide.\n");
        return;
    }

    if (id == NULL) {
        fprintf(stderr, "Erreur : Identifiant de contact requis.\n");
        return;
    }

    // Recherche du contact par ID ou Nom
    contact_t *it = listeContacts->sentinelle->suivant;
    while (it != listeContacts->sentinelle && strcmp(it->id, id) != 0 && strcmp(it->nom, id) != 0) {
        it = it->suivant;
    }

    if (it == listeContacts->sentinelle) {
        fprintf(stderr, "Erreur : Le contact '%s' n'existe pas.\n", id);
        return;
    }

    printf("========== Modification du Contact [%s] ==========\n", it->id);
    printf("1. Modifier le nom (actuel : %s)\n", it->nom);
    printf("2. Modifier le prenom (actuel : %s)\n", it->prenom);
    printf("3. Modifier le commentaire (actuel : %s)\n", it->commentaire);
    printf("4. Annuler\n");
    printf("Choix : ");

    int choix = 0;
    if (scanf("%d", &choix) != 1) {
        while (getchar() != '\n');
        printf("Choix invalide.\n");
        return;
    }
    while (getchar() != '\n'); // Nettoyage du tampon

    char buffer[100];
    switch (choix) {
        case 1:
            printf("Nouveau nom (20 caracteres max) : ");
            if (scanf("%20s", buffer) == 1) {
                free(it->nom);
                it->nom = malloc(strlen(buffer) + 1);
                strcpy(it->nom, buffer);
                printf("Nom mis a jour avec succes.\n");
            }
            while (getchar() != '\n');
            break;
        case 2:
            printf("Nouveau prenom (20 caracteres max) : ");
            if (scanf("%20s", buffer) == 1) {
                free(it->prenom);
                it->prenom = malloc(strlen(buffer) + 1);
                strcpy(it->prenom, buffer);
                printf("Prenom mis a jour avec succes.\n");
            }
            while (getchar() != '\n');
            break;
        case 3:
            printf("Nouveau commentaire (20 caracteres max) : ");
            if (scanf("%20s", buffer) == 1) {
                free(it->commentaire);
                it->commentaire = malloc(strlen(buffer) + 1);
                strcpy(it->commentaire, buffer);
                printf("Commentaire mis a jour avec succes.\n");
            }
            while (getchar() != '\n');
            break;
        case 4:
            printf("Modification annulee.\n");
            break;
        default:
            printf("Option invalide.\n");
            break;
    }
}

static void addkeys(liste_contact_t *listeContacts, const char *id) {
    /// \brief Genere et ajoute une nouvelle paire de cles publique/privee a la fiche d'un contact
    if (listeContacts == NULL || listeContacts->nb_contacts == 0) {
        fprintf(stderr, "Erreur : La liste des contacts est vide.\n");
        return;
    }

    if (id == NULL) {
        fprintf(stderr, "Erreur : Identifiant ou nom de contact requis.\n");
        return;
    }

    contact_t *it = listeContacts->sentinelle->suivant;
    while (it != listeContacts->sentinelle && strcmp(it->id, id) != 0 && strcmp(it->nom, id) != 0) {
        it = it->suivant;
    }

    if (it == listeContacts->sentinelle) {
        fprintf(stderr, "Erreur : Le contact '%s' n'existe pas.\n", id);
        return;
    }

    char keyId[50];
    char type[20];

    printf("Nom de la cle (keyid) : ");
    if (scanf("%49s", keyId) != 1) {
        while (getchar() != '\n');
        return;
    }
    while (getchar() != '\n');

    printf("Type de la cle (\"crypt\" ou \"sign\") : ");
    if (scanf("%19s", type) != 1) {
        while (getchar() != '\n');
        return;
    }
    while (getchar() != '\n');

    if (strcmp(type, "crypt") != 0 && strcmp(type, "sign") != 0) {
        fprintf(stderr, "Type invalide. Les types autorises sont 'crypt' ou 'sign'.\n");
        return;
    }

    // Verifier si la cle existe deja chez ce contact
    if (it->listeCles == NULL) {
        it->listeCles = creerListeCles();
    } else {
        cles_t *kIt = it->listeCles->sentinelle->suivant;
        while (kIt != it->listeCles->sentinelle) {
            if (strcmp(kIt->keyId, keyId) == 0) {
                fprintf(stderr, "La cle '%s' existe deja pour ce contact.\n", keyId);
                return;
            }
            kIt = kIt->suivant;
        }
    }

    // Generation et ajout de la cle
    keyPair_t nouvellePaire;
    genKeysRabin_GMP(&nouvellePaire.pubKey, &nouvellePaire.privKey, MAX_PRIME);

    cles_t *nouvelleCle = creerCleValeur(keyId, type, nouvellePaire);
    if (nouvelleCle == NULL) {
        fprintf(stderr, "Erreur d'allocation memoire pour la cle.\n");
        return;
    }

    cles_t *tmp = it->listeCles->sentinelle->precedent;
    it->listeCles->sentinelle->precedent = nouvelleCle;
    nouvelleCle->suivant = it->listeCles->sentinelle;
    nouvelleCle->precedent = tmp;
    tmp->suivant = nouvelleCle;
    it->listeCles->nb_elem++;

    printf("Cle '%s' (%s) ajoutee avec succes au contact '%s'.\n", keyId, type, it->id);
}

static void rmcontact(liste_contact_t *listeContacts, const char *id) {
    /// \brief Supprime un contact et libere toute sa liste de cles associee
    if (listeContacts == NULL || listeContacts->nb_contacts == 0) {
        fprintf(stderr, "Erreur : La liste des contacts est vide.\n");
        return;
    }

    if (id == NULL) {
        fprintf(stderr, "Erreur : Identifiant de contact requis.\n");
        return;
    }

    contact_t *it = listeContacts->sentinelle->suivant;
    while (it != listeContacts->sentinelle && strcmp(it->id, id) != 0) {
        it = it->suivant;
    }

    if (it == listeContacts->sentinelle) {
        fprintf(stderr, "Erreur : Le contact '%s' n'existe pas.\n", id);
        return;
    }

    // Retrait de la liste chainee
    it->suivant->precedent = it->precedent;
    it->precedent->suivant = it->suivant;

    // Liberation de la memoire
    free(it->id);
    free(it->nom);
    free(it->prenom);
    if (it->commentaire) free(it->commentaire);
    if (it->listeCles) libererListeCle(it->listeCles);
    free(it);

    listeContacts->nb_contacts--;
    printf("Le contact '%s' et toutes ses cles ont ete supprimes.\n", id);
}


/// 8. Commandes PKI (Certification et Révocation)


static void certify(const liste_cles_t *listeCles, const liste_contact_t *listeContacts, const char *id) {
    /// \brief Genere un fichier de requete de certification (<id>_req.cert)
    if (id == NULL) {
        fprintf(stderr, "Erreur : Identifiant requis pour la certification.\n");
        return;
    }

    // Recherche de la clef (dans la liste globale ou chez un contact)
    cles_t *clef = trouverCle(listeCles, listeContacts, id);

    if (clef == NULL) {
        fprintf(stderr, "Erreur : Impossible de trouver une clef associee a '%s'.\n", id);
        return;
    }

    // Construction du nom de fichier de sortie (ex: "alice_req.cert")
    char nomFichier[150];
    snprintf(nomFichier, sizeof(nomFichier), "%s_req.cert", id);

    FILE *fSortie = openFile(nomFichier, "w");
    if (fSortie == NULL) {
        fprintf(stderr, "Erreur : Impossible de creer le fichier '%s'.\n", nomFichier);
        return;
    }

    // Ecriture du fichier de requete de certification
    fprintf(fSortie, "BEGIN CERTIFICATE REQUEST\n");
    fprintf(fSortie, "ID: %s\n", id);
    fprintf(fSortie, "TYPE: %s\n", clef->type);
    fprintf(fSortie, "PUB_E: %016lx\n", clef->paireCle.pubKey.E);
    fprintf(fSortie, "PUB_N: %016lx\n", clef->paireCle.pubKey.N);
    fprintf(fSortie, "END CERTIFICATE REQUEST\n");

    closeFile(fSortie);

    fprintf(stdout, "Requete de certification generee avec succes dans '%s'.\n", nomFichier);
}

static void revoke(const liste_cles_t *listeCles, const liste_contact_t *listeContacts, const char *id) {
    /// \brief Genere un fichier de requete de revocation (<id>_req.revoke)
    if (id == NULL) {
        fprintf(stderr, "Erreur : Identifiant requis pour la revocation.\n");
        return;
    }

    // Recherche de la cle rattachee a l'identifiant
    cles_t *clef = trouverCle(listeCles, listeContacts, id);

    if (clef == NULL) {
        fprintf(stderr, "Erreur : Impossible de trouver une cle associee a '%s'.\n", id);
        return;
    }

    // Construction du nom de fichier de sortie (ex: "alice_req.revoke")
    char nomFichier[150];
    snprintf(nomFichier, sizeof(nomFichier), "%s_req.revoke", id);

    FILE *fSortie = openFile(nomFichier, "w");
    if (fSortie == NULL) {
        fprintf(stderr, "Erreur : Impossible de creer le fichier '%s'.\n", nomFichier);
        return;
    }

    // ecriture du fichier de demande de revocation
    fprintf(fSortie, "BEGIN REVOCATION REQUEST\n");
    fprintf(fSortie, "ID: %s\n", id);
    fprintf(fSortie, "KEY_N: %016lx\n", clef->paireCle.pubKey.N);
    fprintf(fSortie, "REASON: Key compromised or user requested revocation\n");
    fprintf(fSortie, "END REVOCATION REQUEST\n");

    closeFile(fSortie);

    fprintf(stdout, "Requete de revocation generee avec succes dans '%s'.\n", nomFichier);
}


/// 9. Persistance (Sauvegarde et Chargement)


static void save(const liste_cles_t *listeCles, const liste_contact_t *listeContacts, const char *fichierSortie) {
    /// \brief Commande 'save' : sauvegarde sur disque l'ensemble des cles globales et de l'annuaire des contacts avec leurs cles
    if (listeCles == NULL || listeContacts == NULL)
    {
        fprintf(stderr, "Erreur : Listes invalides pour la sauvegarde.\n");
        return;
    }

    FILE *sortie = openFile(fichierSortie, "w");
    if (sortie == NULL)
    {
        fprintf(stderr, "Erreur lors de l'ouverture du fichier '%s'.\n", fichierSortie);
        return;
    }

    // 1. Sauvegarde des cles globales
    cles_t *itKey = listeCles->sentinelle->suivant;
    while (itKey != listeCles->sentinelle)
    {
        fprintf(sortie, "KEY %s %s %016lx %016lx %016lx %016lx\n",
                itKey->keyId, itKey->type,
                itKey->paireCle.pubKey.E, itKey->paireCle.pubKey.N,
                itKey->paireCle.privKey.E, itKey->paireCle.privKey.N);
        itKey = itKey->suivant;
    }

    // 2. Sauvegarde des contacts et de leurs cles
    contact_t *itContact = listeContacts->sentinelle->suivant;
    while (itContact != listeContacts->sentinelle)
    {
        if (itContact->listeCles != NULL && itContact->listeCles->nb_elem > 0)
        {
            cles_t *cKey = itContact->listeCles->sentinelle->suivant;
            while (cKey != itContact->listeCles->sentinelle)
            {
                fprintf(sortie, "CONTACT %s %s %s %s %s %s %016lx %016lx %016lx %016lx\n",
                        itContact->id, itContact->nom, itContact->prenom, itContact->commentaire,
                        cKey->keyId, cKey->type,
                        cKey->paireCle.pubKey.E, cKey->paireCle.pubKey.N,
                        cKey->paireCle.privKey.E, cKey->paireCle.privKey.N);
                cKey = cKey->suivant;
            }
        }
        else
        {
            // Contact sans cle
            fprintf(sortie, "CONTACT %s %s %s %s NONE NONE 0 0 0 0\n",
                    itContact->id, itContact->nom, itContact->prenom, itContact->commentaire);
        }
        itContact = itContact->suivant;
    }

    closeFile(sortie);
    printf("Sauvegarde effectuee dans '%s'.\n", fichierSortie);
}

static void savepub(const liste_cles_t *listeCles, const liste_contact_t* listeContacts, 
                    const char *keyId, const char *fichierSortie) {
    /// \brief Commande 'savepub' : exporte la cle publique associee a un keyId (ou "idcontact/keyid") dans un fichier au format Base64
    if (listeCles == NULL || listeCles->nb_elem == 0) {
        fprintf(stderr, "Aucune clef chargee dans le programme.\n");
        return;
    }

    cles_t *it = trouverCle(listeCles, listeContacts, keyId);

    if (it == NULL) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    sauvegarder_cle_publique_base64(it->paireCle.pubKey, fichierSortie);

    printf("Cle publique '%s' sauvegardee dans '%s'.\n", keyId, fichierSortie);
}

static void load(liste_cles_t *listeCles, liste_contact_t *listeContacts, const char *fichierEntree) {
    /// \brief Commande 'load' : charge et reconstruit la liste des cles globales ainsi que l'annuaire des contacts depuis un fichier de sauvegarde
    if (listeCles == NULL || listeContacts == NULL)
    {
        fprintf(stderr, "Erreur : Listes invalides pour le chargement.\n");
        return;
    }

    FILE *entree = openFile(fichierEntree, "r");
    if (entree == NULL)
    {
        fprintf(stderr, "Erreur lors de l'ouverture du fichier '%s'.\n", fichierEntree);
        return;
    }

    char tag[20];
    char keyId[100], type[20];
    char id[100], nom[50], prenom[50], comm[100];
    uint64_t pubE, pubN, privE, privN;

    while (fscanf(entree, "%19s", tag) == 1)
    {
        if (strcmp(tag, "KEY") == 0)
        {
            if (fscanf(entree, "%99s %19s %lx %lx %lx %lx", keyId, type, &pubE, &pubN, &privE, &privN) == 6)
            {
                cles_t *nouvelleCle = malloc(sizeof(cles_t));
                if (nouvelleCle != NULL)
                {
                    nouvelleCle->keyId = malloc(strlen(keyId) + 1);
                    nouvelleCle->type = malloc(strlen(type) + 1);
                    strcpy(nouvelleCle->keyId, keyId);
                    strcpy(nouvelleCle->type, type);

                    nouvelleCle->paireCle.pubKey.E = pubE;
                    nouvelleCle->paireCle.pubKey.N = pubN;
                    nouvelleCle->paireCle.privKey.E = privE;
                    nouvelleCle->paireCle.privKey.N = privN;

                    nouvelleCle->precedent = listeCles->sentinelle->precedent;
                    nouvelleCle->suivant = listeCles->sentinelle;
                    listeCles->sentinelle->precedent->suivant = nouvelleCle;
                    listeCles->sentinelle->precedent = nouvelleCle;
                    listeCles->nb_elem++;
                }
            }
        }
        else if (strcmp(tag, "CONTACT") == 0)
        {
            if (fscanf(entree, "%99s %49s %49s %99s %99s %19s %lx %lx %lx %lx",
                       id, nom, prenom, comm, keyId, type, &pubE, &pubN, &privE, &privN) == 10)
            {
                // Recherche si le contact existe deja dans la liste
                contact_t *cIt = listeContacts->sentinelle->suivant;
                while (cIt != listeContacts->sentinelle && strcmp(cIt->id, id) != 0)
                {
                    cIt = cIt->suivant;
                }

                if (cIt == listeContacts->sentinelle)
                {
                    // Creation d'un nouveau contact
                    cIt = calloc(1, sizeof(contact_t));
                    cIt->id = malloc(strlen(id) + 1);
                    cIt->nom = malloc(strlen(nom) + 1);
                    cIt->prenom = malloc(strlen(prenom) + 1);
                    cIt->commentaire = malloc(strlen(comm) + 1);
                    strcpy(cIt->id, id);
                    strcpy(cIt->nom, nom);
                    strcpy(cIt->prenom, prenom);
                    strcpy(cIt->commentaire, comm);
                    cIt->listeCles = creerListeCles();

                    cIt->precedent = listeContacts->sentinelle->precedent;
                    cIt->suivant = listeContacts->sentinelle;
                    listeContacts->sentinelle->precedent->suivant = cIt;
                    listeContacts->sentinelle->precedent = cIt;
                    listeContacts->nb_contacts++;
                }

                // Ajout de la cle si le contact a des cles enregistrees
                if (strcmp(keyId, "NONE") != 0)
                {
                    cles_t *nouvelleCle = malloc(sizeof(cles_t));
                    if (nouvelleCle != NULL)
                    {
                        nouvelleCle->keyId = malloc(strlen(keyId) + 1);
                        nouvelleCle->type = malloc(strlen(type) + 1);
                        strcpy(nouvelleCle->keyId, keyId);
                        strcpy(nouvelleCle->type, type);

                        nouvelleCle->paireCle.pubKey.E = pubE;
                        nouvelleCle->paireCle.pubKey.N = pubN;
                        nouvelleCle->paireCle.privKey.E = privE;
                        nouvelleCle->paireCle.privKey.N = privN;

                        nouvelleCle->precedent = cIt->listeCles->sentinelle->precedent;
                        nouvelleCle->suivant = cIt->listeCles->sentinelle;
                        cIt->listeCles->sentinelle->precedent->suivant = nouvelleCle;
                        cIt->listeCles->sentinelle->precedent = nouvelleCle;
                        cIt->listeCles->nb_elem++;
                    }
                }
            }
        }
    }

    closeFile(entree);
    printf("Chargement effectue depuis '%s'.\n", fichierEntree);
}


/// 10. Fonction principale de l'interprète


void interprete() {
    /// \brief Boucle principale interactive traitant les commandes saisies par l'utilisateur sur la console
    char entree_usr [200];
    char* tab_args[6];
    char* arg;
    int taille;
    liste_cles_t* listeCles = creerListeCles();
    liste_contact_t* listeContacts = creerListeContacts();

    do {
        taille = 0;
        printf("IT> ");

        //Recuperation de l'entree utilisateur
        fgets(entree_usr, 200, stdin);
        char* position_newline = strchr(entree_usr, '\n');
        if (position_newline != NULL)
            *position_newline = '\0';
        else
            while(getchar() != '\n' );

        //Separation de l'entree en commande arg arg ...
        arg = strtok(entree_usr, " ");
        while (arg!= NULL && taille < 6) {
            tab_args[taille] = arg;
            taille ++;
            arg = strtok(NULL, " ");
        }

        //Connexion des commandes avec les differentes fonctions
        if (taille == 0) continue;
        //commande help
        if (taille == 1 && strcmp(tab_args[0], "help") == 0) {
            help();
        }
        //  Commande listkeys [<keyid>] 
       else if ((taille == 1 || taille == 2) && strcmp(tab_args[0], "listkeys") == 0) {
            if (taille == 1) listKeys(listeCles, NULL);
            else listKeys(listeCles, tab_args[1]);
        }
        //  Commande rmkeys <keyid> (supporte aussi idcontact/keyid) 
        else if (taille == 2 && strcmp(tab_args[0], "rmkeys") == 0) {
            rmkeys(listeCles, listeContacts, tab_args[1]);
        }
        //  Commande newkeys <keyid> <type>
        else if (taille == 3 && strcmp(tab_args[0], "newkeys") == 0) {
            newkeys(listeCles, tab_args[1], tab_args[2]);
        }
        //  Commande crypt <filein> <fileout> <keyid> 
        else if (taille == 4 && strcmp(tab_args[0], "crypt") == 0) {
            crypt(tab_args[1], tab_args[2], tab_args[3], listeCles, listeContacts);
        }
        //  Commande uncrypt <filein> <fileout> <keyid> 
        else if (taille == 4 && strcmp(tab_args[0], "uncrypt") == 0) {
            uncrypt(tab_args[1], tab_args[2], tab_args[3], listeCles, listeContacts);
        }
        //  Commande bin-2b64 <filein> <fileout> 
        else if (taille == 3 && strcmp(tab_args[0], "bin-2b64") == 0) {
            bin2b64(tab_args[1], tab_args[2]);
        }
        //  Commande b64-2bin <filein> <fileout> 
        else if (taille == 3 && strcmp(tab_args[0], "b64-2bin") == 0) {
            b642bin(tab_args[1], tab_args[2]);
        }
        //  Commande listcontacts [<id>] [<nom>] 
        else if (taille >= 1 && taille <= 3 && strcmp(tab_args[0], "listcontacts") == 0) {
            if (taille == 1) {
                listcontacts(listeContacts, NULL, NULL);
            } else if (taille == 2) {
                listcontacts(listeContacts, tab_args[1], NULL);
            } else {
                listcontacts(listeContacts, tab_args[1], tab_args[2]);
            }
        }
        //  Commande addcontact <id> 
        else if (taille == 2 && strcmp(tab_args[0], "addcontact") == 0) {
            addcontacts(listeContacts, tab_args[1]);
        }
        //  Commande save [<fileout>] 
        else if (taille >= 1 && taille <= 2 && strcmp(tab_args[0], "save") == 0) {
            if (taille == 1) {
                save(listeCles, listeContacts, "cles.save");
            } else {
                save(listeCles, listeContacts, tab_args[1]);
            }
        }
        //  Commande savepub <keyid> <fileout> 
        else if (taille == 3 && strcmp(tab_args[0], "savepub") == 0) {
            savepub(listeCles, listeContacts, tab_args[1], tab_args[2]);
        }
        //  Commande load [<filein>] 
        else if (taille >= 1 && taille <= 2 && strcmp(tab_args[0], "load") == 0) {
            if (taille == 1) {
                load(listeCles, listeContacts, "cles.save");
            } else {
                load(listeCles, listeContacts, tab_args[1]);
            }
        }
        //  Commande show <keyid> ["pub"] ["priv"] 
        else if (taille >= 2 && taille <= 4 && strcmp(tab_args[0], "show") == 0) {
            if (taille == 2) {
                show(listeCles, listeContacts, tab_args[1], NULL, NULL);
            } else if (taille == 3) {
                show(listeCles, listeContacts, tab_args[1], tab_args[2], NULL);
            } else {
                show(listeCles, listeContacts, tab_args[1], tab_args[2], tab_args[3]);
            }
        }
        //  Commande signtext <filein> <keyid> <fileout> 
        else if (taille == 4 && strcmp(tab_args[0], "signtext") == 0) {
            signtext(tab_args[1], tab_args[2], tab_args[3], listeCles);
        }
        //  Commande verifysign <filein> <filesign> <keyid> 
        else if (taille == 4 && strcmp(tab_args[0], "verifysign") == 0) {
            verifysign(tab_args[1], tab_args[2], tab_args[3], listeCles);
        }
        //  Commande certify <id> 
        else if (taille == 2 && strcmp(tab_args[0], "certify") == 0) {
            certify(listeCles, listeContacts, tab_args[1]);
        }
        //  Commande revoke <id> 
        else if (taille == 2 && strcmp(tab_args[0], "revoke") == 0) {
            revoke(listeCles, listeContacts, tab_args[1]);
        } //  Commande modifycontact <id> 
        else if (taille == 2 && strcmp(tab_args[0], "modifycontact") == 0) {
            modifycontact(listeContacts, tab_args[1]);
        }
        //  Commande addkeys <id|nom> 
        else if (taille == 2 && strcmp(tab_args[0], "addkeys") == 0) {
            addkeys(listeContacts, tab_args[1]);
        }
        //  Commande rmcontact <id> 
        else if (taille == 2 && strcmp(tab_args[0], "rmcontact") == 0) {
            rmcontact(listeContacts, tab_args[1]);
        }
        //  Commande inconnue 
        else if (strcmp(tab_args[0], "quit") != 0) {
            fprintf(stderr, "Commande invalide\n");
        }
    } while (taille == 0 || strcmp(tab_args[0], "quit") != 0);

    printf("Fermeture du programme...\n");

    libererListeCle(listeCles);
    libererListeContacts(listeContacts);
}

