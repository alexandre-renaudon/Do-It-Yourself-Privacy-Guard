#ifndef __PHASE_3_H__
#define __PHASE_3_H__

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "../Phase2/phase2.h"

/**
 * @brief Lance l'interpreteur interactif des phases 3 et 4.
 *
 * Lit les commandes sur stdin, affiche les resultats sur stdout et les erreurs
 * sur stderr. Les commandes invalides ou refusees n'arretent pas la boucle;
 * l'utilisateur peut poursuivre avec une nouvelle commande. La boucle se
 * termine lorsque la commande quit est saisie ou lorsque l'entree atteint EOF.
 *
 * @return Aucun statut; les erreurs sont signalees par les messages affiches.
 */
void interprete();

#endif
