
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
        printf("[OK] %s\n",nom);
    }
    else
    {
        nbEchecs++;
        printf("[ECHEC] %s\n",nom);
    }
}

static char *lireFichier(const char *nom)
{
    FILE *f = fopen(nom, "rb");

    if (f == NULL )
    {
        perror(nom);
        exit(1);
    }

    fseek(f, 0,SEEK_END);
    long taille =ftell(f);
    rewind(f);

    char *contenu = malloc(taille +1);

    if (contenu == NULL)
    {
        perror("malloc");
        fclose(f);
        exit(1);
    }

    size_t lu = fread(contenu, 1, taille,f);
    contenu[lu] ='\0';

    fclose(f);
    return contenu;
}

// lance l'interpreteur avec les commandes donnees et retourne tout ce qu'il a affiche (stdout + stderr)//
static char *executer(const char *commandes)
{
    FILE *f = fopen(SCRIPT, "w");

    if (f == NULL)
    {
       perror(SCRIPT);
       exit(1);
    }

    fputs(commandes, f);
    fclose(f);
    dernierStatut = system("./bin/main < " SCRIPT " > " SORTIE " 2>&1");

    return lireFichier(SORTIE);    }

static int contient(const char *sortie,const char *texte)
{
    return strstr(sortie, texte) != NULL;   }

/* Linterpreteur n'a pas plante et a bien traite la commande quit*/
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

// copie dans buffer la ligne de sortie qui contient debut (chaine vide si absente)///
static void extraireLigne(const char *sortie, const char *debut, char *buffer, size_t taille)
{
    buffer[0] = '\0';

    const char *position = strstr(sortie, debut);

    if (position == NULL) return;

    size_t longueur = strcspn(position, "\n");

    if (longueur >= taille) longueur = taille - 1;

    memcpy(buffer, position, longueur);
    buffer[longueur] = '\0';
}

static void test_help(void)
{
    printf("\n--- Help ---\n");

    char *sortie = executer("help\nquit\n");

    verifier("help : syntaxe de crypt", contient(sortie, "crypt <fileIn> <fileOut> <keyid"));
    verifier("help : argument optionnel entre []", contient(sortie, "listkeys [keyid]"));
    verifier("help : argument obligatoire entre <>", contient(sortie, "rmcontact <id>"));
    verifier("help : legende des symboles", contient(sortie, "obligatoire") && contient(sortie, "optionnel"));

    const char *commandes[] ={"listkeys","newkeys", "rmkeys", "crypt", "uncrypt", "bin-2b64", "b64-2bin",
                               "save", "savepub", "load","show", "listcontacts", "addcontact",
                               "modifycontact", "addkeys","rmcontact","help","quit"};

    int toutes = 1;

    for (size_t i = 0; i < sizeof(commandes) / sizeof(commandes[0]); i++)
    {
        if (!contient(sortie, commandes[i]))
        {
            printf("    commande absente de l'aide : %s\n", commandes[i]);
            toutes = 0;  }
    }

    verifier("help :toutes les commandes sont decrites", toutes);
    verifier("help :l'interprete continue normalement", termineNormalement(sortie));

    free(sortie);
}

static void test_cles(void)
{
    printf("\n--- newkeys / listkeys/ rmkeys ---\n");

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
    verifier("newkeys : identificateur deja utilise refuse", contient(sortie, "L'identificateur : boulot"));
    verifier("newkeys : type invalide refuse",contient(sortie, "est invalide"));
    verifier("listkeys : keyid inconnu", contient(sortie, "Le keyid : inconnu n'existe pas"));
    verifier("rmkeys : suppression d'une clef", contient(sortie, "La clef boulot a ete supprimee"));
    verifier("rmkeys : clef deja supprimee", contient(sortie, "identificateur de clef inconnu"));
    verifier("cles : l'interprete continue normalement", termineNormalement(sortie));

    free(sortie);
}

static void test_contacts(void)
{
    printf("\n--- contacts---\n");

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
        "0\n"
        "listcontacts jeannot\n"
        "modifycontact zzz\n"
        "rmcontact jeannot\n"
        "rmcontact jeannot\n"
        "listcontacts\n"
        "quit\n");

    verifier("addcontact + listcontacts : toutes les informations",
             contient(sortie, "id : jeannot | nom : Dupuis | prenom : Jean | commentaire : voisin du dessus"));
    verifier("addcontact : Identificateur deja utilise refuse", contient(sortie, "existant"));
    verifier("listcontacts : contact inconnu", contient(sortie, "n'existe pas"));
    verifier("modifycontact : menu affiche", contient(sortie, "Modification du contact 'jeannot'"));
    verifier("modifycontact :le nom est modifie", contient(sortie, "nom : Martin"));
    verifier("rmcontact : suppression", contient(sortie, "ont ete supprimes"));
    verifier("rmcontact : liste vide ensuite", contient(sortie, "Liste des contacts vide"));
    verifier("contacts : l'interprete continue normalement", termineNormalement(sortie));

    free(sortie);
}

static void test_chiffrement(void)
{
    printf("\n--- chiffrement avec une clef de contact + base 64 ---\n");

    FILE *f = fopen("fichiers/msg_test.txt", "wb");

    if (f == NULL)
    {
        perror("fichiers/msg_test.txt");
        exit(1);  }

    fputs("Bonjour,ceci est un message de test pour la phase 3\nLigne 2 : ete a Toulouse.\n",f);
    fclose(f);

    char *sortie = executer(
        "newkeys boulot crypt\n"
        "newkeys sig sign\n"
        "savepub boulot fichiers/pub_test.b64\n"
        "addcontact jeannot\n"
        "Dupuis\n"
        "Jean\n"
        "commentaire\n"
        "addkeys jeannot kb crypt\n"
        "fichiers/pub_test.b64\n"
        "crypt fichiers/msg_test.txt fichiers/msg_test.enc jeannot/kb\n"
        "uncrypt fichiers/msg_test.enc fichiers/msg_test.dec boulot\n"
        "uncrypt fichiers/msg_test.enc fichiers/refuse.dec jeannot/kb\n"
        "crypt fichiers/msg_test.txt fichiers/refuse.enc sig\n"
        "crypt fichiers/inexistant.txt fichiers/refuse2.enc boulot\n"
        "bin-2b64 fichiers/msg_test.enc fichiers/msg_test.b64\n"
        "b64-2bin fichiers/msg_test.b64 fichiers/msg_test.back\n"
        "show jeannot/kb\n"
        "listkeys\n"
        "quit\n");

    verifier("addkeys : clef publique ajoutee au contact", contient(sortie, "Clef 'kb'"));
    verifier("crypt jeannot/kb puis uncrypt boulot : fichier retrouve identique",
             fichiersIdentiques("fichiers/msg_test.txt", "fichiers/msg_test.dec"));
    verifier("uncrypt avec une clef de contact refuse", contient(sortie, "ne contient pas de clef priv"));
    verifier("crypt avec une clef de type sign refuse", contient(sortie, "n'est pas de type 'crypt'"));
    verifier("crypt : fichier d'entree introuvable signale", contient(sortie, "inexistant.txt"));
    verifier("bin-2b64 puis b64-2bin : fichier chiffre retrouve identique",
             fichiersIdentiques("fichiers/msg_test.enc", "fichiers/msg_test.back"));
    verifier("show d'une clef de contact : pas de clef privee", contient(sortie, "non disponible"));
    verifier("chiffrement : l'interprete continue apres les erreurs", termineNormalement(sortie));

    free(sortie);

    remove("fichiers/msg_test.txt");
    remove("fichiers/msg_test.enc");
    remove("fichiers/msg_test.dec");
    remove("fichiers/msg_test.b64");
    remove("fichiers/msg_test.back");
    remove("fichiers/pub_test.b64");
    remove("fichiers/refuse.dec");
    remove("fichiers/refuse.enc");
    remove("fichiers/refuse2.enc");
}

static void test_save_load(void)
{
    printf("\n--- save / load --\n");

    char *sortie1 = executer(
        "newkeys boulot crypt\n"
        "newkeys sig sign\n"
        "savepub boulot fichiers/pub_sl.b64\n"
        "addcontact jeannot\n"
        "Dupuis\n"
        "Jean\n"
        "voisin du dessus\n"
        "addkeys jeannot kb crypt\n"
        "fichiers/pub_sl.b64\n"
        "show boulot\n"
        "save fichiers/sauvegarde_test.txt\n"
        "quit\n");

    verifier("save : sauvegarde effectuee",contient(sortie1, "Sauvegarde effectuee"));

    char *sortie2 =executer(
        "load fichiers/sauvegarde_test.txt\n"
        "listkeys\n"
        "listcontacts\n"
        "show boulot\n"
        "show jeannot/kb pub\n"
        "load fichiers/sauvegarde_test.txt\n"
        "load fichiers/inexistant_sauvegarde.txt\n"
        "listkeys\n"
        "quit\n");

    verifier("load : 2 clefs, 1 contact, 1 clef de contact", contient(sortie2, "2 clef(s), 1 contact(s), 1 clef(s) de contact"));
    verifier("load : clef de type sign retrouvee", contient(sortie2, "keyid : sig | type : sign") );
    verifier("load : contact retrouve avec son commentaire", contient(sortie2, "commentaire : voisin du dessus"));
    verifier("load : Clef du contact retrouvee", contient(sortie2, "keyid : kb | type : crypt"));
    verifier("load :doublons ignores au deuxieme chargement", contient(sortie2, "ligne(s) ignoree(s)"));

    char ligne1[200], ligne2[200];

    extraireLigne(sortie1, "Cle privee", ligne1,sizeof(ligne1));
    extraireLigne(sortie2, "Cle privee",ligne2, sizeof(ligne2));

    verifier("load : meme clef privee avant et apres sauvegarde", ligne1[0] != '\0' && strcmp(ligne1, ligne2) ==0);
    verifier("load : l'interprete continue meme avec un fichier introuvable", termineNormalement(sortie2));

    free(sortie1);
    free(sortie2);

    remove("fichiers/pub_sl.b64");
    remove("fichiers/sauvegarde_test.txt");
}

static void test_commandes_invalides(void)
{
    printf("\n_ commandes invalides _\n");

    char *sortie = executer (
        "blabla\n"
        "\n"
        "listkeys a b c\n"
        "crypt a\n"
        "rmkeys\n"
        "quit\n"  );

    verifier("commande inconnue signalee", contient(sortie, "Commande invalide"));
    verifier("ligne vide et mauvais nombre d'arguments ne font pas planter", termineNormalement(sortie));

    free(sortie); }

int main(void)
{
    printf("** TESTS PHASE 3(interpreteur) *\n");

    test_help();
    test_cles();
    test_contacts();
    test_chiffrement();
    test_save_load();
    test_commandes_invalides();
    remove(SCRIPT);
    remove(SORTIE);
    printf("\nBILAN PHASE 3 : %s (%d/%d tests reussis)\n",nbEchecs == 0 ? "OK" : "ECHEC", nbTests - nbEchecs, nbTests);

    return nbEchecs== 0 ? 0 : 1;
}
