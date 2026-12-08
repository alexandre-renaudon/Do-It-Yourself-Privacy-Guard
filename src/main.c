/// Programme principal du projet
/// Oriente vers l'interpreteur des phases 3-4, le registre phase 5 ou les tests

#include "./Phase3/phase3.h"
#include "./Phase5/phase5.h"

#include <errno.h>
#include <sys/wait.h>
#include <unistd.h>

FILE *logfp;

typedef enum
{
    MODE_TERMINAL_COURANT,
    MODE_NOUVEAU_TERMINAL
} ModeExecutionTests;

static int lireChoix(const char *invite, char *choix, size_t capacite)
{
    printf("%s", invite);
    fflush(stdout);

    if (fgets(choix, capacite, stdin) == NULL)
    {
        if (ferror(stdin))
            perror("Lecture du menu");
        return 0;
    }

    size_t longueur = strlen(choix);
    if (longueur > 0 && choix[longueur - 1] == '\n')
    {
        choix[--longueur] = '\0';
    }
    else if (!feof(stdin))
    {
        int caractere;
        while ((caractere = fgetc(stdin)) != '\n' && caractere != EOF)
            ;
        fprintf(stderr, "Choix trop long.\n");
        return -1;
    }

    if (longueur > 0 && choix[longueur - 1] == '\r')
        choix[longueur - 1] = '\0';

    return 1;
}

static const char *cheminExecutableTest(int phase)
{
    switch (phase)
    {
    case 1:
        return "./bin/phase1";
    case 2:
        return "./bin/phase2";
    case 3:
        return "./bin/phase3";
    case 4:
        return "./bin/phase4";
    case 5:
        return "./bin/phase5";
    default:
        return NULL;
    }
}

static int executerTest(int phase, ModeExecutionTests mode)
{
    const char *chemin = cheminExecutableTest(phase);
    if (chemin == NULL)
        return 1;

    pid_t processus = fork();
    if (processus < 0)
    {
        perror("Impossible de lancer le test");
        return 1;
    }

    if (processus == 0)
    {
        if (mode == MODE_NOUVEAU_TERMINAL)
        {
            static char commandeTerminal[] =
                "\"$1\"; statut=$?; "
                "printf '\\nCode de sortie des tests : %d\\n' \"$statut\"; "
                "printf 'Appuyez sur Entree pour fermer ce terminal...'; "
                "IFS= read -r confirmation; exit \"$statut\"";
            char *arguments[] = {
                "x-terminal-emulator", "-e", "sh", "-c",
                commandeTerminal, "tests-phase", (char *)chemin, NULL
            };
            execvp(arguments[0], arguments);
        }
        else
        {
            execl(chemin, chemin, (char *)NULL);
        }

        perror(mode == MODE_NOUVEAU_TERMINAL ? "Lancement de x-terminal-emulator" : chemin);
        _exit(127);
    }

    int statut;
    while (waitpid(processus, &statut, 0) < 0)
    {
        if (errno != EINTR)
        {
            perror("Attente de la fin des tests");
            return 1;
        }
    }

    if (!WIFEXITED(statut))
        return 1;
    return WEXITSTATUS(statut);
}

static int lancerSuite(int phase, ModeExecutionTests mode)
{
    const char *chemin = cheminExecutableTest(phase);
    if (access(chemin, X_OK) != 0)
    {
        if (errno == ENOENT)
            fprintf(stderr, "Executable de test absent : %s. Lancez d'abord make all.\n", chemin);
        else
            perror(chemin);
        return 1;
    }

    int code = executerTest(phase, mode);
    printf("%sBilan lanceur phase %d : %s (code %d)\n",
           mode == MODE_TERMINAL_COURANT ? "\n" : "",
           phase, code == 0 ? "OK" : "ECHEC", code);
    return code;
}

static int menuTests(void)
{
    char choix[32];
    int echecGlobal = 0;

    while (1)
    {
        printf("\n=== Tests des phases ===\n"
               "1. Tests de la phase 1\n"
               "2. Tests de la phase 2\n"
               "3. Tests de la phase 3\n"
               "4. Tests de la phase 4\n"
               "5. Tests de la phase 5\n"
               "6. Tous les tests, a la suite\n"
               "0. Retour au menu principal\n");

        int lecture = lireChoix("Choix : ", choix, sizeof(choix));
        if (lecture == 0)
            return echecGlobal;
        if (lecture < 0)
            continue;
        if (strcmp(choix, "0") == 0)
            return echecGlobal;

        int premierePhase;
        int dernierePhase;
        if (strcmp(choix, "6") == 0)
        {
            premierePhase = 1;
            dernierePhase = 5;
        }
        else if (choix[0] >= '1' && choix[0] <= '5' && choix[1] == '\0')
        {
            premierePhase = choix[0] - '0';
            dernierePhase = premierePhase;
        }
        else
        {
            fprintf(stderr, "Choix invalide; entrez un nombre de 0 a 6.\n");
            continue;
        }

        ModeExecutionTests mode = MODE_TERMINAL_COURANT;
        lecture = lireChoix("Mode : [1] terminal courant (defaut), [2] nouveau terminal par phase : ",
                            choix, sizeof(choix));
        if (lecture == 0)
            return echecGlobal;
        if (lecture < 0)
            continue;
        if (choix[0] != '\0' && strcmp(choix, "1") != 0)
        {
            if (strcmp(choix, "2") == 0)
                mode = MODE_NOUVEAU_TERMINAL;
            else
            {
                fprintf(stderr, "Choix invalide; le terminal courant est le choix par defaut.\n");
                continue;
            }
        }

        int echecs = 0;
        for (int phase = premierePhase; phase <= dernierePhase; phase++)
            echecs += lancerSuite(phase, mode) != 0;
        echecGlobal |= echecs != 0;

        printf("\nBilan de la selection : %s (%d phase(s) en echec)\n",
               echecs == 0 ? "OK" : "ECHEC", echecs);
    }
}

int main(void)
{
    char choix[32];
    int codeRetour = 0;

    logfp = openFile("./logs/logfp.log", "w");

    while (1)
    {
        printf("\n=== Do It Yourself Privacy Guard ===\n"
               "1. Interpreteur des phases 3-4\n"
               "2. Registre de certification phase 5\n"
               "3. Tests des phases\n"
               "0. Quitter\n");

        int lecture = lireChoix("Choix : ", choix, sizeof(choix));
        if (lecture == 0)
            break;
        if (lecture < 0)
            continue;

        if (strcmp(choix, "0") == 0)
        {
            break;
        }
        else if (strcmp(choix, "1") == 0)
        {
            interprete();
        }
        else if (strcmp(choix, "2") == 0)
        {
            if (!bouclePhase5(stdin, stdout, stderr))
            {
                fprintf(stderr, "La boucle de la phase 5 s'est terminee avec une erreur.\n");
                codeRetour = 1;
                break;
            }
        }
        else if (strcmp(choix, "3") == 0)
        {
            if (menuTests() != 0)
                codeRetour = 1;
        }
        else
        {
            fprintf(stderr, "Choix invalide; entrez 0, 1, 2 ou 3.\n");
        }
    }

    closeFile(logfp);
    return codeRetour;
}
