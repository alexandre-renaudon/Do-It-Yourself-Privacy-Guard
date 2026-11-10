/// Programme principal du projet
/// Appelle l'interprète de commande

#include "./Phase3/phase3.h"

FILE* logfp;

int main() {
    logfp =  openFile("./logs/logfp.log","w");
    interprete();
    closeFile(logfp);
    return 0;
}
