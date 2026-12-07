#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

FILE *logfp;

#define SCRIPT "fichiers/tmp_script.txt"
#define SORTIE "fichiers/tmp_sortie.txt"

static int nbTests = 0;
static int nbEchecs = 0;
static int dernierStatut = 0;

static void verifier(const char *nom, int condition)
{
    nbTests++;

    if (condition)
    {
        printf("[OK] %s\n", nom);
    }
    else
    {
        nbEchecs++;
        printf("[ECHEC] %s\n", nom);
    }
}

static char *lireFichier(const char *nom)
{
    FILE *f = fopen(nom, "rb");

    if (f == NULL)
    {
        perror(nom);
        exit(1);
    }

    fseek(f, 0, SEEK_END);
    long taille = ftell(f);
    rewind(f);

    char *contenu = malloc(taille + 1);

    if (contenu == NULL)
    {
        perror("malloc");
        fclose(f);
        exit(1);
    }

    size_t lu = fread(contenu, 1, taille, f);
    contenu[lu] = '\0';

    fclose(f);
    return contenu;
}

// lance l'interpreteur avec les commandes donnees et retourne tout ce qu'il a affiche (stdout + stderr)
static char *executer(const char *commandes)
{
    FILE *f = fopen(SCRIPT, "w");

    if (f == NULL)
    {
       perror(SCRIPT);
       exit(1);
    }

    fputs("1\n", f);
    fputs(commandes, f);
    fclose(f);
    dernierStatut = system("./bin/main < " SCRIPT " > " SORTIE " 2>&1");

    return lireFichier(SORTIE);
}

static int contient(const char *sortie, const char *texte)
{
    return strstr(sortie, texte) != NULL;
}

/* L'interpreteur n'a pas plante et a bien traite la commande quit */
static int termineNormalement(const char *sortie)
{
    return dernierStatut == 0 && contient(sortie, "Fermeture du programme");
}

static int fichiersIdentiques(const char *nom1, const char *nom2)
{
    FILE *f1 = fopen(nom1, "rb");
    FILE *f2 = fopen(nom2, "rb");

    if (f1 == NULL || f2 == NULL)
    {
        if (f1 != NULL) fclose(f1);
        if (f2 != NULL) fclose(f2);
        return 0;
    }

    int c1, c2, identiques = 1;

    do
    {
        c1 = fgetc(f1);
        c2 = fgetc(f2);

        if (c1 != c2)
        {
            identiques = 0;
            break;
        }
    } while (c1 != EOF);

    fclose(f1);
    fclose(f2);
    return identiques;
}

static size_t compterOccurrences(const char *texte, const char *recherche)
{
    size_t compte = 0;
    size_t longueur = strlen(recherche);

    while ((texte = strstr(texte, recherche)) != NULL)
    {
        compte++;
        texte += longueur;
    }

    return compte;
}

static int fichierNonVide(const char *nom)
{
    FILE *f = fopen(nom, "rb");
    if (f == NULL) return 0;
    int resultat = fseek(f, 0, SEEK_END) == 0 && ftell(f) > 0;
    fclose(f);
    return resultat;
}

static int permissionsSauvegardePrivees(const char *nom)
{
    struct stat informations;
    return stat(nom, &informations) == 0 &&
           (informations.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO)) ==
               (S_IRUSR | S_IWUSR);
}

static int ecrireEntreeCle(FILE *f, int cleContact, const char *keyId, const char *type)
{
    const uint64_t exposantPublic = UINT64_C(17);
    const uint64_t modulo = UINT64_C(4295229443);
    const uint64_t exposantPrive = UINT64_C(2779181297);

    if (cleContact)
    {
        return fprintf(f, "CONTACT alice Dupont Alice test %s %s %016llx %016llx %016llx %016llx\n",
                       keyId, type,
                       (unsigned long long)exposantPublic,
                       (unsigned long long)modulo,
                       (unsigned long long)exposantPrive,
                       (unsigned long long)modulo) >= 0;
    }

    return fprintf(f, "KEY %s %s %016llx %016llx %016llx %016llx\n",
                   keyId, type,
                   (unsigned long long)exposantPublic,
                   (unsigned long long)modulo,
                   (unsigned long long)exposantPrive,
                   (unsigned long long)modulo) >= 0;
}

static void test_help(void)
{
    printf("\n--- Help ---\n");

    char *sortie = executer("help\nquit\n");

    // Verification basee sur votre help() reelle
    verifier("help : syntaxe de crypt", contient(sortie, "crypt <fileIn> <fileOut> <keyid|idcontact/idclef>"));
    verifier("help : argument optionnel entre []", contient(sortie, "listkeys [keyid]"));
    verifier("help : argument obligatoire entre <>", contient(sortie, "rmcontact <id>"));
    verifier("help : legende des symboles", contient(sortie, "obligatoire") && contient(sortie, "optionnel"));

    const char *commandes[] = {"listkeys", "newkeys", "rmkeys", "crypt", "uncrypt", "bin-2b64", "b64-2bin",
                               "save", "savepub", "load", "show", "signtext", "verifysign", "certify",
                               "revoke", "listcontacts", "addcontact", "modifycontact", "addkeys",
                               "rmcontact", "help", "quit"};

    int toutes = 1;

    for (size_t i = 0; i < sizeof(commandes) / sizeof(commandes[0]); i++)
    {
        if (!contient(sortie, commandes[i]))
        {
            printf("    commande absente de l'aide : %s\n", commandes[i]);
            toutes = 0;
        }
    }

    verifier("help : toutes les commandes sont decrites", toutes);
    verifier("help : l'interprete continue normalement", termineNormalement(sortie));

    free(sortie);
}

static void test_cles(void)
{
    printf("\n--- newkeys / listkeys / rmkeys ---\n");

    char *sortie = executer(
        "newkeys boulot crypt\n"
        "newkeys sig sign\n"
        "newkeys boulot crypt\n"
        "newkeys x autre\n"
        "listkeys\n"
        "listkeys boulot\n"
        "listkeys inconnu\n"
        "rmkeys boulot\n"
        "rmkeys boulot\n"
        "listkeys\n"
        "quit\n");

    verifier("listkeys : clef de type crypt", contient(sortie, "keyid : boulot | type : crypt"));
    verifier("listkeys : clef de type sign", contient(sortie, "keyid : sig | type : sign"));
    verifier("newkeys : identificateur deja utilise refuse", contient(sortie, "existe deja dans l'annuaire"));
    verifier("newkeys : type invalide refuse", contient(sortie, "invalide"));
    verifier("listkeys : keyid inconnu", contient(sortie, "Le keyid : inconnu n'existe pas"));
    verifier("rmkeys : suppression d'une clef", contient(sortie, "supprime"));
    verifier("rmkeys : clef deja supprimee", contient(sortie, "n'existe pas"));
    verifier("cles : l'interprete continue normalement", termineNormalement(sortie));

    free(sortie);
}

static void test_contacts(void)
{
    printf("\n--- contacts ---\n");

    char *sortie = executer(
        "addcontact jeannot\n"
        "Dupuis\n"
        "Jean\n"
        "voisin du dessus\n"
        "addcontact jeannot\n"
        "listcontacts\n"
        "listcontacts Dupuis\n"
        "listcontacts zzz\n"
        "modifycontact jeannot\n"
        "1\n"
        "Martin\n"
        "listcontacts jeannot\n"
        "rmcontact jeannot\n"
        "listcontacts\n"
        "quit\n");

    verifier("addcontact + listcontacts : toutes les informations",
             contient(sortie, "id : jeannot") && contient(sortie, "nom : Dupuis"));
    verifier("addcontact : Identificateur deja utilise refuse", contient(sortie, "deja existant"));
    verifier("listcontacts : contact inconnu", contient(sortie, "n'existe pas"));
    verifier("modifycontact : menu affiche", contient(sortie, "Modification du Contact [jeannot]"));
    verifier("modifycontact : le nom est modifie", contient(sortie, "nom : Martin"));
    verifier("rmcontact : suppression", contient(sortie, "supprimes"));
    verifier("rmcontact : liste vide ensuite", contient(sortie, "vide"));
    verifier("contacts : l'interprete continue normalement", termineNormalement(sortie));

    free(sortie);
}

static void test_addkeys_modification_et_pki(void)
{
    printf("\n--- addkeys, modification et requetes PKI ---\n");

    char *sortie = executer(
        "newkeys globalKey crypt\n"
        "addcontact alice\n"
        "Dupont\n"
        "Alice\n"
        "collegue\n"
        "addkeys alice\n"
        "contactKey\n"
        "crypt\n"
        "addkeys alice\n"
        "contactKey\n"
        "crypt\n"
        "show alice/contactKey pub priv\n"
        "show globalKey pub invalid\n"
        "modifycontact alice\n"
        "2\n"
        "Alicia\n"
        "modifycontact alice\n"
        "3\n"
        "voisine\n"
        "listcontacts alice\n"
        "save fichiers/contact_modification_test.save\n"
        "certify globalKey\n"
        "revoke globalKey\n"
        "savepub globalKey fichiers/global_cle_publique_test.b64\n"
        "quit\n");

    char *certificat = lireFichier("globalKey_req.cert");
    char *revocation = lireFichier("globalKey_req.revoke");
    char *contactSauvegarde = lireFichier("fichiers/contact_modification_test.save");
    verifier("addkeys ajoute la cle au contact", contient(sortie, "contactKey | type : crypt"));
    verifier("addkeys refuse un doublon", contient(sortie, "existe deja pour ce contact"));
    verifier("show accepte les options publique et privee", contient(sortie, "Cle publique") &&
             contient(sortie, "Cle privee"));
    verifier("show refuse une option invalide", contient(sortie, "Option invalide : invalid"));
    verifier("modifycontact modifie le prenom et le commentaire",
             contient(sortie, "prenom : Alicia") && contient(contactSauvegarde, "alice Dupont Alicia voisine"));
    verifier("certify produit une requete contenant l'identifiant et le type",
             contient(certificat, "BEGIN CERTIFICATE REQUEST") &&
             contient(certificat, "ID: globalKey") && contient(certificat, "TYPE: crypt"));
    verifier("revoke produit une requete de revocation",
             contient(revocation, "BEGIN REVOCATION REQUEST") &&
             contient(revocation, "ID: globalKey") && contient(revocation, "KEY_N:"));
    verifier("savepub produit un fichier non vide", fichierNonVide("fichiers/global_cle_publique_test.b64"));
    verifier("addkeys, modifications et PKI laissent l'interpreteur fonctionner",
             termineNormalement(sortie));

    free(sortie);
    free(certificat);
    free(revocation);
    free(contactSauvegarde);
    remove("globalKey_req.cert");
    remove("globalKey_req.revoke");
    remove("fichiers/global_cle_publique_test.b64");
    remove("fichiers/contact_modification_test.save");
}

static void test_chiffrement(void)
{
    printf("\n--- chiffrement + base 64 ---\n");

    FILE *f = fopen("fichiers/msg_test.txt", "wb");

    if (f == NULL)
    {
        perror("fichiers/msg_test.txt");
        exit(1);
    }

    fputs("Bonjour, ceci est un message de test pour la phase 3\nLigne 2 : ete a Toulouse.\n", f);
    fclose(f);

    char *sortie = executer(
        "newkeys boulot crypt\n"
        "newkeys sig sign\n"
        "crypt fichiers/msg_test.txt fichiers/msg_test.enc boulot\n"
        "uncrypt fichiers/msg_test.enc fichiers/msg_test.dec boulot\n"
        "crypt fichiers/msg_test.txt fichiers/refuse.enc sig\n"
        "bin-2b64 fichiers/msg_test.enc fichiers/msg_test.b64\n"
        "b64-2bin fichiers/msg_test.b64 fichiers/msg_test.back\n"
        "show boulot\n"
        "quit\n");

    verifier("crypt puis uncrypt : fichier retrouve identique",
             fichiersIdentiques("fichiers/msg_test.txt", "fichiers/msg_test.dec"));
    verifier("crypt avec une clef de type sign refuse", contient(sortie, "pas de type 'crypt'"));
    verifier("bin-2b64 puis b64-2bin : fichier chiffre retrouve identique",
             fichiersIdentiques("fichiers/msg_test.enc", "fichiers/msg_test.back"));
    verifier("show d'une clef", contient(sortie, "KeyId : boulot"));
    verifier("chiffrement : l'interprete continue apres les erreurs", termineNormalement(sortie));

    free(sortie);

    remove("fichiers/msg_test.txt");
    remove("fichiers/msg_test.enc");
    remove("fichiers/msg_test.dec");
    remove("fichiers/msg_test.b64");
    remove("fichiers/msg_test.back");
    remove("fichiers/refuse.enc");
}

static void test_save_load(void)
{
    printf("\n--- save / load ---\n");

    const char *fichierSauvegarde = "fichiers/sauvegarde_test.txt";
    remove(fichierSauvegarde);
    FILE *fichierExistant = fopen(fichierSauvegarde, "w");
    int fichierExistantCree = fichierExistant != NULL;
    if (fichierExistant != NULL) {
        fclose(fichierExistant);
        if (chmod(fichierSauvegarde, S_IRWXU | S_IRWXG | S_IRWXO) != 0) {
            perror("chmod fixture sauvegarde");
            fichierExistantCree = 0;
        }
    }

    char *sortie1 = executer(
        "newkeys boulot crypt\n"
        "newkeys sig sign\n"
        "addcontact jeannot\n"
        "Dupuis\n"
        "Jean\n"
        "voisin du dessus\n"
        "save fichiers/sauvegarde_test.txt\n"
        "quit\n");

    verifier("fixture de sauvegarde initialement accessible a tous", fichierExistantCree);
    verifier("save : sauvegarde effectuee", contient(sortie1, "Sauvegarde effectuée") || contient(sortie1, "Sauvegarde effectuee"));
    verifier("save : droits de lecture/ecriture reserves au proprietaire",
             permissionsSauvegardePrivees(fichierSauvegarde));

    char *sortie2 = executer(
        "load fichiers/sauvegarde_test.txt\n"
        "listkeys\n"
        "listcontacts\n"
        "show boulot\n"
        "quit\n");

    verifier("load : clef de type sign retrouvee", contient(sortie2, "keyid : sig | type : sign"));
    verifier("load : contact retrouve", contient(sortie2, "Dupuis"));
    verifier("load : l'interprete continue normalement", termineNormalement(sortie2));

    free(sortie1);
    free(sortie2);

    remove(fichierSauvegarde);
}

static void test_cles_contact_sans_cle_globale(void)
{
    printf("\n--- cles de contact sans cle globale ---\n");

    const char *fixture = "fichiers/contact_cle_test.save";
    FILE *fFixture = fopen(fixture, "w");
    FILE *message = fopen("fichiers/contact_message_test.txt", "wb");
    int fichiersCrees = fFixture != NULL && message != NULL;

    if (!fichiersCrees)
    {
        perror("creation des fichiers de test de cle de contact");
        if (fFixture != NULL) fclose(fFixture);
        if (message != NULL) fclose(message);
        exit(1);
    }

    fichiersCrees = ecrireEntreeCle(fFixture, 1, "contactKey", "crypt") && fclose(fFixture) == 0;
    fputs("message chiffre avec une cle de contact", message);
    fclose(message);

    char *sortie = executer(
        "load fichiers/contact_cle_test.save\n"
        "show alice/contactKey pub\n"
        "savepub alice/contactKey fichiers/contact_cle_test.b64\n"
        "crypt fichiers/contact_message_test.txt fichiers/contact_message_test.enc alice/contactKey\n"
        "uncrypt fichiers/contact_message_test.enc fichiers/contact_message_test.dec alice/contactKey\n"
        "rmkeys alice/contactKey\n"
        "listcontacts alice\n"
        "quit\n");

    verifier("fixture de cle de contact creee", fichiersCrees);
    verifier("show accepte une cle de contact sans cle globale", contient(sortie, "KeyId : contactKey"));
    verifier("savepub accepte une cle de contact sans cle globale",
             contient(sortie, "Cle publique 'alice/contactKey' sauvegardee"));
    verifier("crypt/uncrypt acceptent une cle de contact sans cle globale",
             fichiersIdentiques("fichiers/contact_message_test.txt", "fichiers/contact_message_test.dec"));
    verifier("rmkeys supprime une cle de contact sans cle globale", contient(sortie, "cle 'contactKey' du contact 'alice' a ete supprimee"));
    verifier("la cle supprimee ne figure plus dans la liste du contact",
             !contient(sortie, "keyid : contactKey | type : crypt"));
    verifier("cle de contact : interprete termine normalement", termineNormalement(sortie));

    free(sortie);
    remove(fixture);
    remove("fichiers/contact_message_test.txt");
    remove("fichiers/contact_message_test.enc");
    remove("fichiers/contact_message_test.dec");
    remove("fichiers/contact_cle_test.b64");
}

static void test_signature_invalide(void)
{
    printf("\n--- validation des signatures ---\n");

    const char *fixture = "fichiers/signature_cle_test.save";
    FILE *fFixture = fopen(fixture, "w");
    FILE *message = fopen("fichiers/signature_message.txt", "wb");
    FILE *messageVide = fopen("fichiers/signature_message_vide.txt", "wb");
    FILE *signatureVide = fopen("fichiers/signature_vide.b64", "wb");
    int fichiersCrees = fFixture != NULL && message != NULL && messageVide != NULL && signatureVide != NULL;

    if (!fichiersCrees)
    {
        perror("creation des fichiers de test de signature");
        if (fFixture != NULL) fclose(fFixture);
        if (message != NULL) fclose(message);
        if (messageVide != NULL) fclose(messageVide);
        if (signatureVide != NULL) fclose(signatureVide);
        exit(1);
    }

    fichiersCrees = ecrireEntreeCle(fFixture, 0, "signKey", "sign") && fclose(fFixture) == 0;
    fputs("contenu a signer", message);
    fclose(message);
    fclose(messageVide);
    fputs("AAAAAAAAAAA=", signatureVide);
    fclose(signatureVide);

    char *sortie = executer(
        "load fichiers/signature_cle_test.save\n"
        "signtext fichiers/signature_message.txt signKey fichiers/signature_valide.b64\n"
        "verifysign fichiers/signature_message.txt fichiers/signature_valide.b64 signKey\n"
        "signtext fichiers/signature_message_vide.txt signKey fichiers/signature_vide_generee.b64\n"
        "verifysign fichiers/signature_message_vide.txt fichiers/signature_vide.b64 signKey\n"
        "quit\n");

    verifier("fixture de cle de signature creee", fichiersCrees);
    verifier("signature valide acceptee", contient(sortie, "signature est VALIDE"));
    verifier("signature sans bloc signe rejetee",
             contient(sortie, "signature est INVALIDE"));
    verifier("fichier vide refuse a la signature",
             contient(sortie, "fichier vide ou illisible ne peut pas etre signe"));
    verifier("verification de signature : interprete termine normalement", termineNormalement(sortie));

    free(sortie);
    remove(fixture);
    remove("fichiers/signature_message.txt");
    remove("fichiers/signature_message_vide.txt");
    remove("fichiers/signature_valide.b64");
    remove("fichiers/signature_vide.b64");
    remove("fichiers/signature_vide_generee.b64");
}

static void test_load_ignore_doublons(void)
{
    printf("\n--- load : doublons ---\n");

    const char *fixture = "fichiers/doublons_test.save";
    FILE *fFixture = fopen(fixture, "w");
    int fixtureCree = fFixture != NULL;

    if (!fixtureCree)
    {
        perror(fixture);
        exit(1);
    }

    fixtureCree = ecrireEntreeCle(fFixture, 0, "duplicateKey", "crypt") &&
                  ecrireEntreeCle(fFixture, 0, "duplicateKey", "crypt") &&
                  ecrireEntreeCle(fFixture, 1, "duplicateContactKey", "crypt") &&
                  ecrireEntreeCle(fFixture, 1, "duplicateContactKey", "crypt") &&
                  fclose(fFixture) == 0;

    char *sortie = executer(
        "load fichiers/doublons_test.save\n"
        "load fichiers/doublons_test.save\n"
        "listkeys\n"
        "listcontacts\n"
        "quit\n");

    verifier("fixture de doublons creee", fixtureCree);
    verifier("doublons ignores lors des chargements successifs",
             contient(sortie, "entree(s) en double ignoree(s)"));
    verifier("une seule cle globale conservee",
             compterOccurrences(sortie, "keyid : duplicateKey | type : crypt") == 1);
    verifier("une seule cle de contact conservee",
             compterOccurrences(sortie, "keyid : duplicateContactKey | type : crypt") == 1);
    verifier("chargement avec doublons termine normalement", termineNormalement(sortie));

    free(sortie);
    remove(fixture);
}

static void test_load_malforme_et_erreurs_fichier(void)
{
    printf("\n--- load mal forme et erreurs de fichier ---\n");

    const char *fixtureValide = "fichiers/erreurs_fichier_test.save";
    const char *fixtureMalforme = "fichiers/load_malforme_test.save";
    FILE *fValide = fopen(fixtureValide, "w");
    FILE *fMalforme = fopen(fixtureMalforme, "w");
    int fixturesCrees = fValide != NULL && fMalforme != NULL;

    if (!fixturesCrees)
    {
        perror("creation des fixtures de test");
        if (fValide != NULL) fclose(fValide);
        if (fMalforme != NULL) fclose(fMalforme);
        exit(1);
    }

    fixturesCrees = ecrireEntreeCle(fValide, 0, "fileKey", "crypt") &&
                    ecrireEntreeCle(fValide, 0, "signFileKey", "sign") &&
                    ecrireEntreeCle(fMalforme, 0, "shouldRollback", "crypt");
    fputs("KEY incompleteKey crypt 1 2\n", fMalforme);
    if (fclose(fValide) != 0 || fclose(fMalforme) != 0) fixturesCrees = 0;

    remove("fichiers/fichier_absent_test.txt");
    remove("fichiers/fichier_absent_test.enc");
    char *sortie = executer(
        "load fichiers/erreurs_fichier_test.save\n"
        "crypt fichiers/fichier_absent_test.txt fichiers/fichier_absent_test.enc fileKey\n"
        "uncrypt fichiers/fichier_absent_test.enc fichiers/fichier_absent_test.dec fileKey\n"
        "bin-2b64 fichiers/fichier_absent_test.bin fichiers/fichier_absent_test.b64\n"
        "b64-2bin fichiers/fichier_absent_test.b64 fichiers/fichier_absent_test.back\n"
        "signtext fichiers/fichier_absent_test.txt signFileKey fichiers/fichier_absent_test.sign\n"
        "verifysign fichiers/fichier_absent_test.txt fichiers/fichier_absent_test.sign signFileKey\n"
        "save fichiers/dossier_inexistant/sauvegarde.save\n"
        "savepub fileKey fichiers/dossier_inexistant/cle.b64\n"
        "load fichiers/fichier_absent_test.save\n"
        "load fichiers/load_malforme_test.save\n"
        "listkeys\n"
        "quit\n");

    verifier("fixtures de chargement creees", fixturesCrees);
    verifier("crypt, uncrypt et load signalent les fichiers absents sans arreter l'interpreteur",
             contient(sortie, "Fermeture du programme") &&
             contient(sortie, "fichier_absent_test.txt") &&
             contient(sortie, "fichier_absent_test.enc") &&
             contient(sortie, "fichier_absent_test.save") &&
             contient(sortie, "fichier_absent_test.bin") &&
             contient(sortie, "fichier_absent_test.b64") &&
             contient(sortie, "dossier_inexistant"));
    verifier("un fichier de sauvegarde mal forme est signale et annule",
             contient(sortie, "chargement annule"));
    verifier("aucune cle partielle du fichier mal forme n'est ajoutee",
             !contient(sortie, "keyid : shouldRollback"));
    verifier("l'interpreteur termine normalement apres les erreurs de fichier",
             termineNormalement(sortie));

    free(sortie);
    remove(fixtureValide);
    remove(fixtureMalforme);
    remove("fichiers/fichier_absent_test.enc");
    remove("fichiers/fichier_absent_test.dec");
    remove("fichiers/fichier_absent_test.b64");
    remove("fichiers/fichier_absent_test.back");
    remove("fichiers/fichier_absent_test.sign");
}

static void test_commandes_invalides(void)
{
    printf("\n--- commandes invalides ---\n");

    char *sortie = executer(
        "blabla\n"
        "\n"
        "listkeys a b c\n"
        "crypt a\n"
        "rmkeys\n"
        "quit\n");

    verifier("commande inconnue signalee", contient(sortie, "Commande invalide"));
    verifier("ligne vide et mauvais nombre d'arguments ne font pas planter", termineNormalement(sortie));

    free(sortie);
}

static void test_fin_entree_interactive(void)
{
    printf("\n--- fin d'entree interactive ---\n");

    char *sortie = executer("help");
    verifier("EOF apres une commande sans quit ferme proprement l'interpreteur",
             termineNormalement(sortie));
    free(sortie);

    sortie = executer("addcontact contactIncomplet\nNom\n");
    verifier("EOF pendant la saisie d'un contact est signalee et termine proprement",
             contient(sortie, "saisie du prenom interrompue") &&
             termineNormalement(sortie));
    free(sortie);

    sortie = executer(
        "addcontact contactMenu\n"
        "Nom\n"
        "Prenom\n"
        "Commentaire\n"
        "modifycontact contactMenu\n");
    verifier("EOF dans le menu modifycontact est gere sans blocage",
             contient(sortie, "saisie du choix interrompue") &&
             termineNormalement(sortie));
    free(sortie);

    sortie = executer(
        "addcontact contactCle\n"
        "Nom\n"
        "Prenom\n"
        "Commentaire\n"
        "addkeys contactCle\n");
    verifier("EOF dans le menu addkeys est gere sans blocage",
             contient(sortie, "saisie du keyid interrompue") &&
             termineNormalement(sortie));
    free(sortie);

    sortie = executer(
        "addcontact contactInvalide\n"
        "Nom\n"
        "Prenom\n"
        "Commentaire\n"
        "modifycontact contactInvalide\n"
        "pas-un-entier\n"
        "addkeys contactInvalide\n"
        "keyInvalide\n"
        "autre\n"
        "rmcontact absent\n"
        "quit\n");
    verifier("choix et type invalides ainsi que contact inconnu sont signales",
             contient(sortie, "Choix invalide") &&
             contient(sortie, "types autorises") &&
             contient(sortie, "Le contact 'absent' n'existe pas"));
    verifier("les erreurs de saisie interactive ne bloquent pas l'interpreteur",
             termineNormalement(sortie));
    free(sortie);
}

static void test_phase4_et_contacts(void)
{
    printf("\n--- Phase 4 : commandes et clefs publiques des contacts ---\n");

    const char *nomAnnuaire = "fichiers/p4_contact.save";
    const char *nomMessage = "fichiers/p4_contact.txt";

    FILE *annuaire = fopen(nomAnnuaire, "w");
    FILE *message = fopen(nomMessage, "wb");

    if (annuaire == NULL || message == NULL)
    {
        perror("Preparation du test Phase 4");

        if (annuaire != NULL)
            fclose(annuaire);

        if (message != NULL)
            fclose(message);

        verifier("Preparation du test Phase 4", 0);
        return;
    }

    /* Clefs personnelles completes et clefs publiques du contact. */
    int preparationOK = fputs(
        "KEY crypt crypt 10001 e8d6ca6163 e4ef1e3081 e8d6ca6163\n"
        "KEY sign sign 10001 e8d92cc0a3 1fa386ac99 e8d92cc0a3\n"
        "CONTACT alice Dupont Alice test crypt crypt 10001 e8d6ca6163 0 0\n"
        "CONTACT alice Dupont Alice test sign sign 10001 e8d92cc0a3 0 0\n",
        annuaire) != EOF;

    if (fputs("abc", message) == EOF)
        preparationOK = 0;

    if (fclose(annuaire) != 0)
        preparationOK = 0;

    if (fclose(message) != 0)
        preparationOK = 0;

    verifier("Preparation du test Phase 4", preparationOK);

    if (!preparationOK)
    {
        remove(nomAnnuaire);
        remove(nomMessage);
        return;
    }

    /* Supprimer les anciens resultats eventuels de ce test. */
    remove("fichiers/p4_d.bin");
    remove("fichiers/p4_s.bin");
    remove("fichiers/p4_sig.b64");

    char *sortie = executer(
        "load fichiers/p4_contact.save\n"
        "sha256 fichiers/p4_contact.txt\n"

        "signtext fichiers/p4_contact.txt sign fichiers/p4_sig.b64\n"
        "verifysign fichiers/p4_contact.txt fichiers/p4_sig.b64 alice/sign\n"

        "signcrypt fichiers/p4_contact.txt fichiers/p4_d.bin fichiers/p4_s.bin alice/crypt sign\n"
        "verifycrypt fichiers/p4_contact.txt fichiers/p4_s.bin alice/sign crypt\n"

        "verifycrypt fichiers/p4_contact.save fichiers/p4_s.bin alice/sign crypt\n"

        "signcrypt fichiers/p4_contact.txt fichiers/p4_d.bin fichiers/p4_s.bin crypt alice/sign\n"
        "verifycrypt fichiers/p4_contact.txt fichiers/p4_s.bin alice/sign alice/crypt\n"
        "verifycrypt fichiers/p4_contact.txt fichiers/p4_s.bin crypt sign\n"
        "quit\n");

    verifier("sha256 : empreinte correcte depuis l'interprete", contient(sortie, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));

    verifier("signcrypt : chiffrement avec la cle publique du contact", fichierNonVide("fichiers/p4_d.bin") && fichierNonVide("fichiers/p4_s.bin"));

    verifier("verifycrypt : cle publique de signature du contact acceptee", compterOccurrences(sortie, "OK : Le digest chiffre et signe correspond au fichier.") == 1);

    verifier("verifysign : cle publique de signature du contact acceptee", fichierNonVide("fichiers/p4_sig.b64") && contient(sortie, "signature est VALIDE"));

    verifier("verifycrypt : signature d'un autre fichier refusee", contient(sortie, "ECHEC : Digest chiffre et signe invalide ou verification impossible."));

    verifier("signcrypt : signature avec une cle de contact refusee", contient(sortie, "cle personnelle de signature introuvable"));

    verifier("verifycrypt : dechiffrement avec une cle de contact refuse", contient(sortie, "cle personnelle de chiffrement introuvable"));

    verifier("verifycrypt : mauvais types de clefs refuses", contient(sortie, "une cle de type 'sign' et une cle de type 'crypt'"));

    verifier("Phase 4 : l'interprete continue apres les erreurs", termineNormalement(sortie));

    free(sortie);

    remove(nomAnnuaire);
    remove(nomMessage);
    remove("fichiers/p4_d.bin");
    remove("fichiers/p4_s.bin");
    remove("fichiers/p4_sig.b64");
}

int main(void)
{
    printf("** TESTS PHASE 3 (interpreteur) **\n");

    test_help();
    test_cles();
    test_contacts();
    test_addkeys_modification_et_pki();
    test_chiffrement();
    test_save_load();
    test_cles_contact_sans_cle_globale();
    test_signature_invalide();
    test_phase4_et_contacts();
    test_load_ignore_doublons();
    test_load_malforme_et_erreurs_fichier();
    test_commandes_invalides();
    test_fin_entree_interactive();


    remove(SCRIPT);
    remove(SORTIE);

    int codeSortie = nbEchecs == 0 ? 0 : 1;
    printf("\nBILAN_PHASE phase=3 status=%s passed=%d failed=%d total=%d exit_code=%d\n",
           codeSortie == 0 ? "OK" : "ECHEC",
           nbTests - nbEchecs, nbEchecs, nbTests, codeSortie);

    return codeSortie;
}