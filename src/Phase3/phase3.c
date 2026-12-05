#include "phase3.h"
#include "../Phase4/phase4.h"

static int lireTokenSaisie(char *destination, size_t capacite) {
    if (destination == NULL || capacite == 0) return 0;

    int caractere;
    do {
        caractere = getchar();
    } while (caractere != EOF && isspace((unsigned char)caractere));

    if (caractere == EOF) return 0;

    size_t longueur = 0;
    while (caractere != EOF && !isspace((unsigned char)caractere)) {
        if (longueur + 1 < capacite) {
            destination[longueur++] = (char)caractere;
        }
        caractere = getchar();
    }
    destination[longueur] = '\0';

    while (caractere != EOF && caractere != '\n') {
        caractere = getchar();
    }

    return longueur > 0;
}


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
    if (listeCles == NULL) return NULL;
    listeCles->sentinelle = malloc(sizeof(cles_t));
    if (listeCles->sentinelle == NULL) {
        free(listeCles);
        return NULL;
    }
    listeCles->sentinelle->suivant = listeCles->sentinelle->precedent = listeCles->sentinelle;
    listeCles->nb_elem = 0;
    return listeCles;
}

static cles_t* creerCleValeur(char* keyId, char* type,keyPair_t nouvellesCles) {
    /// \brief Alloue et initialise un nouveau maillon de cle avec son identifiant, son type et sa paire de cles
    cles_t* ajout = malloc(sizeof(cles_t));
    if (ajout == NULL) return NULL;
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
    if (listeCle == NULL) return;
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
    if (listeContacts == NULL) return NULL;
    listeContacts->sentinelle = malloc(sizeof(contact_t));
    if (listeContacts->sentinelle == NULL) {
        free(listeContacts);
        return NULL;
    }
    listeContacts->sentinelle->suivant = listeContacts->sentinelle->precedent = listeContacts->sentinelle;
    listeContacts->nb_contacts = 0;
    return listeContacts;
}

static void libererListeContacts(liste_contact_t* listeContacts) {
    /// \brief Libere la mémoire de tous les contacts de la liste, de leurs cles associees et de la sentinelle
    if (listeContacts == NULL) return;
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
    if (keyId == NULL) return;

    char *slashPos = strchr(keyId, '/');

    if (slashPos == NULL) {
        if (listeCles == NULL || listeCles->nb_elem == 0) {
            fprintf(stdout, "Aucune clef chargee dans le programme.\n");
            return;
        }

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
            kIt->precedent->suivant = kIt->suivant;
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
    if (keyId == NULL) {
        fprintf(stderr, "Erreur : Identifiant de cle requis.\n");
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
    if (keyId == NULL) {
        fprintf(stderr, "Erreur : Identifiant de cle requis.\n");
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

    if (!chiffrageBlocFichier(fileIn, fileOut, it->paireCle.pubKey)) {
        fprintf(stderr, "Erreur : le fichier n'a pas pu etre chiffre.\n");
    }
}

static void uncrypt(const char *fileIn, const char *fileOut, const char *keyId, 
                    const liste_cles_t* listeCles, const liste_contact_t* listeContacts) {
    /// \brief dechiffre un fichier en utilisant la clef privee de la paire associee au keyId (type doit etre "crypt")
    if (keyId == NULL) {
        fprintf(stderr, "Erreur : Identifiant de cle requis.\n");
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

    if (!dechiffrage_bloc_fichier(fileIn, fileOut, it->paireCle.privKey)) {
        fprintf(stderr, "Erreur : le fichier n'a pas pu etre dechiffre.\n");
    }
}

static void bin2b64(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'bin-2b64' : convertit un fichier binaire en fichier Base64
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entree et de sortie requis.\n");
        return;
    }

    if (conversion_binaire_chiffre_vers_base64(fileIn, fileOut)) {
        fprintf(stdout, "Conversion du fichier binaire '%s' vers Base64 '%s' effectuee.\n", fileIn, fileOut);
    } else {
        fprintf(stderr, "Erreur : conversion du fichier binaire vers Base64 impossible.\n");
    }
}

static void b642bin(const char *fileIn, const char *fileOut) {
    /// \brief Commande 'b64-2bin' : convertit un fichier Base64 en fichier binaire
    if (fileIn == NULL || fileOut == NULL) {
        fprintf(stderr, "Erreur : Fichiers d'entree et de sortie requis.\n");
        return;
    }

    // Appel de votre fonction de conversion
    if (conversion_base64_vers_binaire_chiffre(fileIn, fileOut)) {
        fprintf(stdout, "Conversion du fichier Base64 '%s' vers binaire '%s' effectuee.\n", fileIn, fileOut);
    }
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

    printf("--- Signature, hash et certification ---\n");
    printf("signtext <fileIn> <keyid> <fileOut>           : signe un fichier avec la clef privee (type sign), resultat en base 64\n");
    printf("verifysign <fileIn> <fileSign> <keyid|idcontact/idclef> : verifie la signature d'un fichier avec la clef publique (type sign)\n");
    printf("sha256 <fileIn>                               : affiche le digest SHA-256 du fichier\n");
    printf("signcrypt <fileIn> <digestBin> <signatureBin> <cleCrypt> <cleSign> : chiffre le digest puis le signe, sorties binaires\n");
    printf("verifycrypt <fileIn> <signatureBin> <cleSign> <cleCrypt> : verifie et dechiffre le digest signe\n");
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

/// 6. Commandes de signature électronique et de hash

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

    FILE *fichier = fopen(fileIn, "rb");
    if (fichier == NULL) {
        perror(fileIn);
        return;
    }
    int premierOctet = fgetc(fichier);
    int erreurLecture = ferror(fichier);
    fclose(fichier);
    if (erreurLecture || premierOctet == EOF) {
        fprintf(stderr, "Erreur : Un fichier vide ou illisible ne peut pas etre signe.\n");
        return;
    }

    // Fichier temporaire pour stocker la signature binaire avant encodage Base64
    const char *fichierTempBin = "temp_signature.bin";

    // Signature du fichier par bloc avec la CLe PRIVeE
    // (Utilise votre fonction d'origine pour chiffrer avec la clef privee)
    if (!signerFichierSHA(fileIn, fichierTempBin, it->paireCle.privKey)) {
        remove(fichierTempBin);
        fprintf(stderr, "Erreur : le fichier n'a pas pu etre signe.\n");
        return;
    }

    // Conversion du fichier binaire signe vers le fichier de sortie en Base64
    if (!conversion_binaire_chiffre_vers_base64(fichierTempBin, fileOut)) {
        remove(fichierTempBin);
        fprintf(stderr, "Erreur : la signature n'a pas pu etre encodee.\n");
        return;
    }

    // Supprimer le fichier binaire temporaire
    remove(fichierTempBin);

    fprintf(stdout, "Fichier '%s' signe avec succes. Signature sauvegardee dans '%s' (Base64).\n", fileIn, fileOut);
}

static void verifysign(const char *fileIn, const char *fileSign, const char *keyId, const liste_cles_t* listeCles, const liste_contact_t* listeContacts) {
    /// \brief Verifie la signature en Base64 avec une cle publique personnelle ou de contact, de type "sign"

    // Recherche de la cle dans la liste personnelle ou chez un contact
    cles_t *it = trouverCle(listeCles, listeContacts, keyId);

    if (it == NULL) {
        fprintf(stderr, "Erreur : Le keyid '%s' n'existe pas.\n", keyId);
        return;
    }

    // Verification du type de cle
    if (strcmp(it->type, "sign") != 0) {
        fprintf(stderr, "Erreur : La cle '%s' n'est pas de type 'sign'.\n", keyId);
        return;
    }

    // Creer un temporaire unique pour la signature binaire
    char fichierTempBin[] = "fichiers/verification_signature_XXXXXX";
    int descripteur = mkstemp(fichierTempBin);

    if (descripteur < 0) {
        perror("Creation du fichier temporaire");
        return;
    }

    if (close(descripteur) != 0) {
        perror("Fermeture du fichier temporaire");
        remove(fichierTempBin);
        return;
    }

    // Retrouver la signature binaire depuis le Base64
    if (!conversion_base64_vers_binaire_chiffre(fileSign, fichierTempBin)) {
        remove(fichierTempBin);
        fprintf(stderr, "ECHEC : La signature est INVALIDE ou le fichier a ete altere.\n");
        return;
    }

    // Comparer le digest du fichier au digest signe
    int valide = verifierSignatureSHA(fileIn, fichierTempBin, it->paireCle.pubKey);
    remove(fichierTempBin);

    // Affichage du resultat
    if (valide) {
        fprintf(stdout, "OK : La signature est VALIDE pour le fichier '%s'.\n", fileIn);
    } else {
        fprintf(stderr, "ECHEC : La signature est INVALIDE ou le fichier a ete altere.\n");
    }
}

static void afficherSHA(const char *nomFichier) {
    /// \brief Affiche le digest SHA-256 d'un fichier

    char digestHex[SHA256_BLOCK_SIZE * 2 + 1];

    if (!calculerSHA(nomFichier, digestHex)) {
        return;
    }

    fprintf(stdout, "SHA-256 : %s\n", digestHex);
}

static void signcrypt(const char *fileIn, const char *fichierDigestChiffre, const char *fichierSignatureBin, const char *keyIdChiffrement, const char *keyIdSignature, const liste_cles_t* listeCles, const liste_contact_t* listeContacts) {
    /// \brief Chiffre le digest avec une cle publique puis le signe avec une cle privee personnelle

    // Recherche de la cle publique de chiffrement
    cles_t *cleChiffrement = trouverCle(listeCles, listeContacts, keyIdChiffrement);

    // Recherche de la cle privee personnelle de signature
    cles_t *cleSignature = trouverCle(listeCles, NULL, keyIdSignature);

    if (cleChiffrement == NULL || cleSignature == NULL) {
        fprintf(stderr, "Erreur : cle de chiffrement introuvable ou cle personnelle de signature introuvable.\n");
        return;
    }

    // Verification des types de clefs
    if (strcmp(cleChiffrement->type, "crypt") != 0 || strcmp(cleSignature->type, "sign") != 0) {
        fprintf(stderr, "Erreur : une cle de type 'crypt' et une cle de type 'sign' sont requises.\n");
        return;
    }

    // Chiffrement et signature du digest
    if (!signerDigestChiffreSHA(fileIn, fichierDigestChiffre, fichierSignatureBin, cleChiffrement->paireCle.pubKey, cleSignature->paireCle.privKey)) {
        fprintf(stderr, "Erreur : creation du digest chiffre et signe impossible.\n");
        return;
    }

    fprintf(stdout, "Digest chiffre sauvegarde dans '%s'.\n", fichierDigestChiffre);
    fprintf(stdout, "Signature binaire sauvegardee dans '%s'.\n", fichierSignatureBin);
}

static void verifycrypt(const char *fileIn, const char *fichierSignatureBin, const char *keyIdSignature, const char *keyIdChiffrement, const liste_cles_t* listeCles, const liste_contact_t* listeContacts) {
    /// \brief Verifie et dechiffre un digest signe puis le compare au digest du fichier

    // Recherche de la cle publique de signature
    cles_t *cleSignature = trouverCle(listeCles, listeContacts, keyIdSignature);

    // Recherche de la cle privee personnelle de chiffrement
    cles_t *cleChiffrement = trouverCle(listeCles, NULL, keyIdChiffrement);

    if (cleSignature == NULL || cleChiffrement == NULL) {
        fprintf(stderr, "Erreur : cle de signature introuvable ou cle personnelle de chiffrement introuvable.\n");
        return;
    }

    // Verification des types de clefs
    if (strcmp(cleSignature->type, "sign") != 0 || strcmp(cleChiffrement->type, "crypt") != 0) {
        fprintf(stderr, "Erreur : une cle de type 'sign' et une cle de type 'crypt' sont requises.\n");
        return;
    }

    // Verification du digest chiffre et signe
    int valide = verifierDigestChiffreSHA(fileIn, fichierSignatureBin, cleSignature->paireCle.pubKey, cleChiffrement->paireCle.privKey);

    if (valide) {
        fprintf(stdout, "OK : Le digest chiffre et signe correspond au fichier.\n");
    } else {
        fprintf(stderr, "ECHEC : Digest chiffre et signe invalide ou verification impossible.\n");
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
    if (nouveauContact == NULL) {
        fprintf(stderr, "Erreur : allocation du contact impossible.\n");
        return;
    }
    nouveauContact->id = malloc(strlen(id)+1);
    nouveauContact->listeCles = creerListeCles();
    nouveauContact->nom = malloc(21 * sizeof(char));
    nouveauContact->prenom = malloc(21 * sizeof(char));
    nouveauContact->commentaire = malloc(21 * sizeof(char));
    if (nouveauContact->id == NULL || nouveauContact->listeCles == NULL ||
        nouveauContact->nom == NULL || nouveauContact->prenom == NULL ||
        nouveauContact->commentaire == NULL) {
        fprintf(stderr, "Erreur : allocation des informations du contact impossible.\n");
        free(nouveauContact->id);
        free(nouveauContact->nom);
        free(nouveauContact->prenom);
        free(nouveauContact->commentaire);
        libererListeCle(nouveauContact->listeCles);
        free(nouveauContact);
        return;
    }
    strcpy(nouveauContact->id, id);

    printf("==========Menu de Saisie==========\n");
    printf("Entrez le nom du contact (20 caracteres max): ");
    if (!lireTokenSaisie(nouveauContact->nom, 21)) {
        fprintf(stderr, "Erreur : saisie du nom interrompue.\n");
        free(nouveauContact->id);
        free(nouveauContact->nom);
        free(nouveauContact->prenom);
        free(nouveauContact->commentaire);
        libererListeCle(nouveauContact->listeCles);
        free(nouveauContact);
        return;
    }

    printf("Entrez le prenom du contact (20 caracteres max): ");
    if (!lireTokenSaisie(nouveauContact->prenom, 21)) {
        fprintf(stderr, "Erreur : saisie du prenom interrompue.\n");
        free(nouveauContact->id);
        free(nouveauContact->nom);
        free(nouveauContact->prenom);
        free(nouveauContact->commentaire);
        libererListeCle(nouveauContact->listeCles);
        free(nouveauContact);
        return;
    }

    printf("Ajouter un commentaire (20 caracteres max): ");
    if (!lireTokenSaisie(nouveauContact->commentaire, 21)) {
        fprintf(stderr, "Erreur : saisie du commentaire interrompue.\n");
        free(nouveauContact->id);
        free(nouveauContact->nom);
        free(nouveauContact->prenom);
        free(nouveauContact->commentaire);
        libererListeCle(nouveauContact->listeCles);
        free(nouveauContact);
        return;
    }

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

    char saisie[32];
    if (!lireTokenSaisie(saisie, sizeof(saisie))) {
        fprintf(stderr, "Erreur : saisie du choix interrompue.\n");
        return;
    }
    errno = 0;
    char *finSaisie;
    long valeurChoix = strtol(saisie, &finSaisie, 10);
    if (errno == ERANGE || finSaisie == saisie || *finSaisie != '\0' ||
        valeurChoix < INT_MIN || valeurChoix > INT_MAX) {
        printf("Choix invalide.\n");
        return;
    }
    int choix = (int)valeurChoix;

    char buffer[21];
    switch (choix) {
        case 1:
            printf("Nouveau nom (20 caracteres max) : ");
            if (!lireTokenSaisie(buffer, sizeof(buffer))) {
                fprintf(stderr, "Erreur : saisie du nom interrompue.\n");
                return;
            }
            char *nouveauNom = malloc(strlen(buffer) + 1);
            if (nouveauNom == NULL) {
                fprintf(stderr, "Erreur : allocation du nom impossible.\n");
                return;
            }
            strcpy(nouveauNom, buffer);
            free(it->nom);
            it->nom = nouveauNom;
            printf("Nom mis a jour avec succes.\n");
            break;
        case 2:
            printf("Nouveau prenom (20 caracteres max) : ");
            if (!lireTokenSaisie(buffer, sizeof(buffer))) {
                fprintf(stderr, "Erreur : saisie du prenom interrompue.\n");
                return;
            }
            char *nouveauPrenom = malloc(strlen(buffer) + 1);
            if (nouveauPrenom == NULL) {
                fprintf(stderr, "Erreur : allocation du prenom impossible.\n");
                return;
            }
            strcpy(nouveauPrenom, buffer);
            free(it->prenom);
            it->prenom = nouveauPrenom;
            printf("Prenom mis a jour avec succes.\n");
            break;
        case 3:
            printf("Nouveau commentaire (20 caracteres max) : ");
            if (!lireTokenSaisie(buffer, sizeof(buffer))) {
                fprintf(stderr, "Erreur : saisie du commentaire interrompue.\n");
                return;
            }
            char *nouveauCommentaire = malloc(strlen(buffer) + 1);
            if (nouveauCommentaire == NULL) {
                fprintf(stderr, "Erreur : allocation du commentaire impossible.\n");
                return;
            }
            strcpy(nouveauCommentaire, buffer);
            free(it->commentaire);
            it->commentaire = nouveauCommentaire;
            printf("Commentaire mis a jour avec succes.\n");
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
    if (!lireTokenSaisie(keyId, sizeof(keyId))) {
        fprintf(stderr, "Erreur : saisie du keyid interrompue.\n");
        return;
    }

    printf("Type de la cle (\"crypt\" ou \"sign\") : ");
    if (!lireTokenSaisie(type, sizeof(type))) {
        fprintf(stderr, "Erreur : saisie du type interrompue.\n");
        return;
    }

    if (strcmp(type, "crypt") != 0 && strcmp(type, "sign") != 0) {
        fprintf(stderr, "Type invalide. Les types autorises sont 'crypt' ou 'sign'.\n");
        return;
    }

    // Verifier si la cle existe deja chez ce contact
    if (it->listeCles == NULL) {
        it->listeCles = creerListeCles();
        if (it->listeCles == NULL) {
            fprintf(stderr, "Erreur : allocation de la liste de cles impossible.\n");
            return;
        }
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

    FILE *fSortie = fopen(nomFichier, "w");
    if (fSortie == NULL) {
        perror(nomFichier);
        return;
    }

    // Ecriture du fichier de requete de certification
    fprintf(fSortie, "BEGIN CERTIFICATE REQUEST\n");
    fprintf(fSortie, "ID: %s\n", id);
    fprintf(fSortie, "TYPE: %s\n", clef->type);
    fprintf(fSortie, "PUB_E: %016lx\n", clef->paireCle.pubKey.E);
    fprintf(fSortie, "PUB_N: %016lx\n", clef->paireCle.pubKey.N);
    fprintf(fSortie, "END CERTIFICATE REQUEST\n");

    if (fclose(fSortie) != 0) {
        fprintf(stderr, "Erreur lors de la fermeture du fichier '%s'.\n", nomFichier);
        return;
    }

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

    FILE *fSortie = fopen(nomFichier, "w");
    if (fSortie == NULL) {
        perror(nomFichier);
        return;
    }

    // ecriture du fichier de demande de revocation
    fprintf(fSortie, "BEGIN REVOCATION REQUEST\n");
    fprintf(fSortie, "ID: %s\n", id);
    fprintf(fSortie, "KEY_N: %016lx\n", clef->paireCle.pubKey.N);
    fprintf(fSortie, "REASON: Key compromised or user requested revocation\n");
    fprintf(fSortie, "END REVOCATION REQUEST\n");

    if (fclose(fSortie) != 0) {
        fprintf(stderr, "Erreur lors de la fermeture du fichier '%s'.\n", nomFichier);
        return;
    }

    fprintf(stdout, "Requete de revocation generee avec succes dans '%s'.\n", nomFichier);
}


/// 9. Persistance (Sauvegarde et Chargement)

static FILE *ouvrirSauvegardeProtegee(const char *fichierSortie) {
    int descripteur = open(fichierSortie, O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK,
                           S_IRUSR | S_IWUSR);
    if (descripteur < 0) {
        perror(fichierSortie);
        return NULL;
    }

    struct stat informations;
    if (fstat(descripteur, &informations) != 0) {
        perror(fichierSortie);
        close(descripteur);
        return NULL;
    }
    if (!S_ISREG(informations.st_mode)) {
        fprintf(stderr, "Erreur : le fichier de sauvegarde doit etre un fichier regulier.\n");
        close(descripteur);
        return NULL;
    }

    if (fchmod(descripteur, S_IRUSR | S_IWUSR) != 0) {
        perror("fchmod sauvegarde");
        close(descripteur);
        return NULL;
    }
    if (ftruncate(descripteur, 0) != 0) {
        perror("ftruncate sauvegarde");
        close(descripteur);
        return NULL;
    }

    FILE *sortie = fdopen(descripteur, "w");
    if (sortie == NULL) {
        perror("fdopen sauvegarde");
        close(descripteur);
        return NULL;
    }
    return sortie;
}

static void save(const liste_cles_t *listeCles, const liste_contact_t *listeContacts, const char *fichierSortie) {
    /// \brief Commande 'save' : sauvegarde sur disque l'ensemble des cles globales et de l'annuaire des contacts avec leurs cles
    if (listeCles == NULL || listeContacts == NULL || fichierSortie == NULL)
    {
        fprintf(stderr, "Erreur : Listes invalides pour la sauvegarde.\n");
        return;
    }

    FILE *sortie = ouvrirSauvegardeProtegee(fichierSortie);
    if (sortie == NULL) return;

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

    int succes = !ferror(sortie);
    if (fclose(sortie) != 0) succes = 0;
    if (!succes) {
        fprintf(stderr, "Erreur lors de l'ecriture du fichier '%s'.\n", fichierSortie);
        return;
    }
    printf("Sauvegarde effectuee dans '%s'.\n", fichierSortie);
}

static void savepub(const liste_cles_t *listeCles, const liste_contact_t* listeContacts, 
                    const char *keyId, const char *fichierSortie) {
    /// \brief Commande 'savepub' : exporte la cle publique associee a un keyId (ou "idcontact/keyid") dans un fichier au format Base64
    if (keyId == NULL) {
        fprintf(stderr, "Erreur : Identifiant de cle requis.\n");
        return;
    }

    cles_t *it = trouverCle(listeCles, listeContacts, keyId);

    if (it == NULL) {
        fprintf(stderr, "Le keyid : %s n'existe pas\n", keyId);
        return;
    }

    if (!sauvegarder_cle_publique_base64(it->paireCle.pubKey, fichierSortie)) {
        fprintf(stderr, "Erreur : la cle publique '%s' n'a pas pu etre sauvegardee.\n", keyId);
        return;
    }

    printf("Cle publique '%s' sauvegardee dans '%s'.\n", keyId, fichierSortie);
}

static char *copierChaine(const char *texte) {
    size_t taille = strlen(texte) + 1;
    char *copie = malloc(taille);
    if (copie != NULL) memcpy(copie, texte, taille);
    return copie;
}

static void detacherCle(liste_cles_t *liste, cles_t *cle) {
    cle->precedent->suivant = cle->suivant;
    cle->suivant->precedent = cle->precedent;
    --liste->nb_elem;
}

static void ajouterCleFin(liste_cles_t *liste, cles_t *cle) {
    cle->precedent = liste->sentinelle->precedent;
    cle->suivant = liste->sentinelle;
    cle->precedent->suivant = cle;
    liste->sentinelle->precedent = cle;
    ++liste->nb_elem;
}

static cles_t *chercherCleLocale(liste_cles_t *liste, const char *keyId) {
    for (cles_t *it = liste->sentinelle->suivant; it != liste->sentinelle; it = it->suivant) {
        if (strcmp(it->keyId, keyId) == 0) return it;
    }
    return NULL;
}

static contact_t *chercherContact(liste_contact_t *liste, const char *id) {
    for (contact_t *it = liste->sentinelle->suivant; it != liste->sentinelle; it = it->suivant) {
        if (strcmp(it->id, id) == 0) return it;
    }
    return NULL;
}

static void detacherContact(liste_contact_t *liste, contact_t *contact) {
    contact->precedent->suivant = contact->suivant;
    contact->suivant->precedent = contact->precedent;
    --liste->nb_contacts;
}

static void ajouterContactFin(liste_contact_t *liste, contact_t *contact) {
    contact->precedent = liste->sentinelle->precedent;
    contact->suivant = liste->sentinelle;
    contact->precedent->suivant = contact;
    liste->sentinelle->precedent = contact;
    ++liste->nb_contacts;
}

static void detruireCle(cles_t *cle) {
    free(cle->keyId);
    free(cle->type);
    free(cle);
}

static void fusionnerCles(liste_cles_t *destination, liste_cles_t *source,
                          size_t *doublonsIgnores) {
    while (source->nb_elem > 0) {
        cles_t *cle = source->sentinelle->suivant;
        detacherCle(source, cle);
        if (chercherCleLocale(destination, cle->keyId) != NULL) {
            ++*doublonsIgnores;
            detruireCle(cle);
        } else {
            ajouterCleFin(destination, cle);
        }
    }
}

static int typeCleValide(const char *type) {
    return strcmp(type, "crypt") == 0 || strcmp(type, "sign") == 0;
}

static void load(liste_cles_t *listeCles, liste_contact_t *listeContacts, const char *fichierEntree) {
    /// \brief Commande 'load' : charge et reconstruit la liste des cles globales ainsi que l'annuaire des contacts depuis un fichier de sauvegarde
    if (listeCles == NULL || listeContacts == NULL || fichierEntree == NULL)
    {
        fprintf(stderr, "Erreur : listes et fichier valides requis pour le chargement.\n");
        return;
    }

    FILE *entree = fopen(fichierEntree, "r");
    if (entree == NULL)
    {
        perror(fichierEntree);
        return;
    }

    liste_cles_t *clesChargees = creerListeCles();
    liste_contact_t *contactsCharges = creerListeContacts();
    if (clesChargees == NULL || contactsCharges == NULL) {
        fprintf(stderr, "Erreur : allocation impossible pour le chargement.\n");
        libererListeCle(clesChargees);
        libererListeContacts(contactsCharges);
        fclose(entree);
        return;
    }

    char tag[20];
    char keyId[100], type[20];
    char id[100], nom[50], prenom[50], comm[100];
    uint64_t pubE, pubN, privE, privN;
    size_t doublonsIgnores = 0;
    int valide = 1;

    for (;;) {
        int lu = fscanf(entree, "%19s", tag);
        if (lu == EOF) {
            if (ferror(entree)) valide = 0;
            break;
        }
        if (lu != 1) {
            valide = 0;
            break;
        }
        if (strcmp(tag, "KEY") == 0)
        {
            if (fscanf(entree, "%99s %19s %lx %lx %lx %lx", keyId, type, &pubE, &pubN, &privE, &privN) != 6 ||
                !typeCleValide(type)) {
                valide = 0;
                break;
            }
                cles_t *existante = clesChargees->sentinelle->suivant;
                while (existante != clesChargees->sentinelle &&
                       strcmp(existante->keyId, keyId) != 0) {
                    existante = existante->suivant;
                }
                if (existante != clesChargees->sentinelle) {
                    doublonsIgnores++;
                    continue;
                }

                keyPair_t paire = {{pubE, pubN}, {privE, privN}};
                cles_t *nouvelleCle = creerCleValeur(keyId, type, paire);
                if (nouvelleCle == NULL) {
                    valide = 0;
                    break;
                }
                ajouterCleFin(clesChargees, nouvelleCle);
        }
        else if (strcmp(tag, "CONTACT") == 0)
        {
            if (fscanf(entree, "%99s %49s %49s %99s %99s %19s %lx %lx %lx %lx",
                       id, nom, prenom, comm, keyId, type, &pubE, &pubN, &privE, &privN) != 10 ||
                (strcmp(keyId, "NONE") != 0 && !typeCleValide(type))) {
                valide = 0;
                break;
            }
                // Recherche si le contact existe deja dans la liste
                contact_t *cIt = contactsCharges->sentinelle->suivant;
                while (cIt != contactsCharges->sentinelle && strcmp(cIt->id, id) != 0)
                {
                    cIt = cIt->suivant;
                }

                if (cIt == contactsCharges->sentinelle)
                {
                    // Creation d'un nouveau contact
                    cIt = calloc(1, sizeof(*cIt));
                    if (cIt == NULL) {
                        valide = 0;
                        break;
                    }
                    cIt->id = copierChaine(id);
                    cIt->nom = copierChaine(nom);
                    cIt->prenom = copierChaine(prenom);
                    cIt->commentaire = copierChaine(comm);
                    cIt->listeCles = creerListeCles();
                    if (cIt->id == NULL || cIt->nom == NULL || cIt->prenom == NULL ||
                        cIt->commentaire == NULL || cIt->listeCles == NULL) {
                        free(cIt->id);
                        free(cIt->nom);
                        free(cIt->prenom);
                        free(cIt->commentaire);
                        libererListeCle(cIt->listeCles);
                        free(cIt);
                        valide = 0;
                        break;
                    }
                    ajouterContactFin(contactsCharges, cIt);
                }

                // Ajout de la cle si le contact a des cles enregistrees
                if (strcmp(keyId, "NONE") != 0)
                {
                    cles_t *existante = cIt->listeCles->sentinelle->suivant;
                    while (existante != cIt->listeCles->sentinelle &&
                           strcmp(existante->keyId, keyId) != 0) {
                        existante = existante->suivant;
                    }

                    if (existante != cIt->listeCles->sentinelle) {
                        doublonsIgnores++;
                    } else {
                        keyPair_t paire = {{pubE, pubN}, {privE, privN}};
                        cles_t *nouvelleCle = creerCleValeur(keyId, type, paire);
                        if (nouvelleCle == NULL) {
                            valide = 0;
                            break;
                        }
                        ajouterCleFin(cIt->listeCles, nouvelleCle);
                    }
                }
        } else {
            valide = 0;
            break;
        }
    }

    if (fclose(entree) != 0) valide = 0;
    if (!valide) {
        fprintf(stderr, "Erreur : fichier '%s' mal forme ou impossible a lire; chargement annule.\n",
                fichierEntree);
        libererListeCle(clesChargees);
        libererListeContacts(contactsCharges);
        return;
    }

    fusionnerCles(listeCles, clesChargees, &doublonsIgnores);
    while (contactsCharges->nb_contacts > 0) {
        contact_t *contactCharge = contactsCharges->sentinelle->suivant;
        detacherContact(contactsCharges, contactCharge);
        contact_t *contactExistant = chercherContact(listeContacts, contactCharge->id);
        if (contactExistant == NULL) {
            ajouterContactFin(listeContacts, contactCharge);
        } else {
            fusionnerCles(contactExistant->listeCles, contactCharge->listeCles,
                          &doublonsIgnores);
            free(contactCharge->id);
            free(contactCharge->nom);
            free(contactCharge->prenom);
            free(contactCharge->commentaire);
            libererListeCle(contactCharge->listeCles);
            free(contactCharge);
        }
    }

    libererListeCle(clesChargees);
    libererListeContacts(contactsCharges);
    if (doublonsIgnores > 0) {
        printf("%zu entree(s) en double ignoree(s).\n", doublonsIgnores);
    }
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
    if (listeCles == NULL || listeContacts == NULL) {
        fprintf(stderr, "Erreur : allocation impossible pour initialiser l'interpreteur.\n");
        libererListeCle(listeCles);
        libererListeContacts(listeContacts);
        return;
    }

    do {
        taille = 0;
        printf("IT> ");

        //Recuperation de l'entree utilisateur
        if (fgets(entree_usr, sizeof(entree_usr), stdin) == NULL) {
            if (ferror(stdin)) perror("stdin");
            break;
        }
        char* position_newline = strchr(entree_usr, '\n');
        if (position_newline != NULL)
            *position_newline = '\0';
        else if (strlen(entree_usr) == sizeof(entree_usr) - 1) {
            int caractere;
            while ((caractere = getchar()) != '\n' && caractere != EOF) {
            }
            fprintf(stderr, "Commande trop longue; elle a ete ignoree.\n");
            continue;
        }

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
        //  Commande verifysign <filein> <filesign> <keyid|idcontact/idclef>
        else if (taille == 4 && strcmp(tab_args[0], "verifysign") == 0) {
            verifysign(tab_args[1], tab_args[2], tab_args[3], listeCles, listeContacts);
        }
        //  Commande sha256 <filein>
        else if (taille == 2 && strcmp(tab_args[0], "sha256") == 0) {
            afficherSHA(tab_args[1]);
        }
        //  Commande signcrypt <filein> <digestBin> <signatureBin> <cleCrypt> <cleSign>
        else if (taille == 6 && strcmp(tab_args[0], "signcrypt") == 0) {
            signcrypt(tab_args[1], tab_args[2], tab_args[3], tab_args[4], tab_args[5], listeCles, listeContacts);
        }
        //  Commande verifycrypt <filein> <signatureBin> <cleSign> <cleCrypt>
        else if (taille == 5 && strcmp(tab_args[0], "verifycrypt") == 0) {
            verifycrypt(tab_args[1], tab_args[2], tab_args[3], tab_args[4], listeCles, listeContacts);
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
