#include "gps.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int couleursActives;

enum {
    COULEUR_NORMAL,
    COULEUR_TITRE,
    COULEUR_ACCENT,
    COULEUR_SUCCES,
    COULEUR_ERREUR
};

static const char *code_couleur(int couleur)
{
    static const char *codes[] = {"\033[0m", "\033[1;36m", "\033[1;33m",
                                  "\033[1;32m", "\033[1;31m"};
    return couleursActives ? codes[couleur] : "";
}

static void afficher_titre(const char *titre)
{
    printf("\n%s== %s ==%s\n", code_couleur(COULEUR_TITRE), titre,
           code_couleur(COULEUR_NORMAL));
}

static int lire_ligne(const char *invite, char *texte, size_t taille)
{
    printf("%s", invite);
    if (fgets(texte, (int)taille, stdin) == NULL) {
        return 0;
    }
    size_t longueur = strlen(texte);
    if (longueur > 0 && texte[longueur - 1] != '\n' && !feof(stdin)) {
        int caractere;
        while ((caractere = getchar()) != '\n' && caractere != EOF) {
        }
        printf("%sSaisie trop longue.%s\n", code_couleur(COULEUR_ERREUR),
               code_couleur(COULEUR_NORMAL));
        return -1;
    }
    if (longueur > 0 && texte[longueur - 1] == '\n') {
        texte[--longueur] = '\0';
    }
    if (longueur > 0 && texte[longueur - 1] == '\r') {
        texte[longueur - 1] = '\0';
    }
    return 1;
}

static char *nettoyer_espaces(char *texte)
{
    while (isspace((unsigned char)*texte)) {
        ++texte;
    }
    size_t longueur = strlen(texte);
    while (longueur > 0 && isspace((unsigned char)texte[longueur - 1])) {
        texte[--longueur] = '\0';
    }
    return texte;
}

static int lire_entier(const char *invite, int *valeur)
{
    char texte[64];
    int resultat = lire_ligne(invite, texte, sizeof(texte));
    if (resultat <= 0) {
        return resultat;
    }
    char *debut = nettoyer_espaces(texte);
    char *fin;
    errno = 0;
    long nombre = strtol(debut, &fin, 10);
    if (debut == fin || *fin != '\0' || errno != 0 ||
        nombre < INT_MIN || nombre > INT_MAX) {
        printf("%sEntrez un nombre entier valide.%s\n",
               code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
        return -1;
    }
    *valeur = (int)nombre;
    return 1;
}

static int lire_distance(const char *invite, double *distanceKm)
{
    char texte[64];
    int resultat = lire_ligne(invite, texte, sizeof(texte));
    if (resultat <= 0) {
        return resultat;
    }
    char *debut = nettoyer_espaces(texte);
    for (char *p = debut; *p != '\0'; ++p) {
        if (*p == ',') {
            *p = '.';
        }
    }
    char *fin;
    errno = 0;
    double valeur = strtod(debut, &fin);
    if (debut == fin || *fin != '\0' || errno != 0 ||
        !(valeur > 0.0) || valeur > 1e12) {
        printf("%sLa distance doit etre un nombre strictement positif.%s\n",
               code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
        return -1;
    }
    *distanceKm = valeur;
    return 1;
}

static int confirmer(const char *invite)
{
    char texte[32];
    int resultat = lire_ligne(invite, texte, sizeof(texte));
    if (resultat <= 0) {
        return 0;
    }
    char *reponse = nettoyer_espaces(texte);
    return strcmp(reponse, "o") == 0 || strcmp(reponse, "O") == 0 ||
           strcmp(reponse, "oui") == 0 || strcmp(reponse, "OUI") == 0;
}

static int contient_sans_casse(const char *texte, const char *recherche)
{
    if (*recherche == '\0') {
        return 1;
    }
    for (const char *debut = texte; *debut != '\0'; ++debut) {
        const char *a = debut;
        const char *b = recherche;
        while (*a != '\0' && *b != '\0' &&
               tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
            ++a;
            ++b;
        }
        if (*b == '\0') {
            return 1;
        }
    }
    return 0;
}

static void afficher_lieux(const Donnees *donnees)
{
    afficher_titre("Lieux disponibles");
    if (donnees->nombreLieux == 0) {
        printf("Aucun lieu pour le moment.\n");
        return;
    }
    printf("  %-6s | %s\n", "ID", "Nom");
    printf("  -------+------------------------------\n");
    for (size_t i = 0; i < donnees->nombreLieux; ++i) {
        printf("  %-6d | %s\n", donnees->lieux[i].id, donnees->lieux[i].nom);
    }
}

static void gerer_lieux(Donnees *donnees)
{
    for (;;) {
        int choix;
        afficher_titre("Gestion des lieux");
        printf("1. Ajouter un lieu\n2. Lister les lieux\n"
               "3. Rechercher un lieu par nom\n4. Supprimer un lieu\n"
               "0. Retour\n");
        int saisie = lire_entier("Votre choix : ", &choix);
        if (saisie == 0) {
            return;
        }
        if (saisie < 0) {
            continue;
        }
        if (choix == 0) {
            return;
        } else if (choix == 1) {
            char nom[GPS_NOM_MAX + 3];
            int resultat = lire_ligne("Nom du lieu : ", nom, sizeof(nom));
            if (resultat == 0) {
                return;
            }
            char *nomNettoye = nettoyer_espaces(nom);
            if (resultat < 0 || *nomNettoye == '\0' ||
                strlen(nomNettoye) > GPS_NOM_MAX || strchr(nomNettoye, '|') != NULL) {
                printf("%sNom invalide : 1 a %d caracteres, sans '|'.%s\n",
                       code_couleur(COULEUR_ERREUR), GPS_NOM_MAX,
                       code_couleur(COULEUR_NORMAL));
                continue;
            }
            if (donnees_nom_existe(donnees, nomNettoye)) {
                printf("%sCe nom de lieu est deja utilise.%s\n",
                       code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
            } else {
                int id;
                if (donnees_ajouter_lieu(donnees, nomNettoye, &id)) {
                    printf("%sLieu ajoute (ID %d).%s\n",
                           code_couleur(COULEUR_SUCCES), id,
                           code_couleur(COULEUR_NORMAL));
                } else {
                    printf("%sID indisponible ou memoire insuffisante.%s\n",
                           code_couleur(COULEUR_ERREUR),
                           code_couleur(COULEUR_NORMAL));
                }
            }
        } else if (choix == 2) {
            afficher_lieux(donnees);
        } else if (choix == 3) {
            char recherche[GPS_NOM_MAX + 3];
            int resultat = lire_ligne("Texte a rechercher : ", recherche,
                                      sizeof(recherche));
            if (resultat == 0) {
                return;
            }
            if (resultat < 0) {
                continue;
            }
            char *terme = nettoyer_espaces(recherche);
            int trouve = 0;
            for (size_t i = 0; i < donnees->nombreLieux; ++i) {
                if (contient_sans_casse(donnees->lieux[i].nom, terme)) {
                    if (!trouve) {
                        afficher_titre("Resultats de recherche");
                    }
                    printf("  ID %-6d %s\n", donnees->lieux[i].id,
                           donnees->lieux[i].nom);
                    trouve = 1;
                }
            }
            if (!trouve) {
                printf("Aucun lieu ne correspond a cette recherche.\n");
            }
        } else if (choix == 4) {
            int id;
            int resultat = lire_entier("ID du lieu a supprimer : ", &id);
            if (resultat == 0) {
                return;
            }
            if (resultat < 0) {
                continue;
            }
            if (donnees_index_lieu(donnees, id) < 0) {
                printf("%sCe lieu n'existe pas.%s\n", code_couleur(COULEUR_ERREUR),
                       code_couleur(COULEUR_NORMAL));
            } else if (confirmer("Supprimer aussi ses trajets ? (o/N) : ") &&
                       donnees_supprimer_lieu(donnees, id)) {
                printf("%sLieu et trajets associes supprimes.%s\n",
                       code_couleur(COULEUR_SUCCES), code_couleur(COULEUR_NORMAL));
            } else {
                printf("Suppression annulee.\n");
            }
        } else {
            printf("%sChoix invalide. Choisissez une option du menu.%s\n",
                   code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
        }
    }
}

static const char *nom_lieu(const Donnees *donnees, int id)
{
    int index = donnees_index_lieu(donnees, id);
    return index >= 0 ? donnees->lieux[index].nom : "(lieu inconnu)";
}

static void afficher_trajets(const Donnees *donnees)
{
    afficher_titre("Trajets disponibles (deux sens)");
    if (donnees->nombreTrajets == 0) {
        printf("Aucun trajet pour le moment.\n");
        return;
    }
    printf("  %-6s | %-22s <-> %-22s | %s\n", "ID", "Depart", "Arrivee",
           "Distance");
    printf("  -------+-------------------------+-------------------------+----------\n");
    for (size_t i = 0; i < donnees->nombreTrajets; ++i) {
        const Trajet *trajet = &donnees->trajets[i];
        printf("  %-6d | %-22s <-> %-22s | %.2f km\n", trajet->id,
               nom_lieu(donnees, trajet->departId),
               nom_lieu(donnees, trajet->arriveeId), trajet->distanceKm);
    }
}

static void gerer_trajets(Donnees *donnees)
{
    for (;;) {
        int choix;
        afficher_titre("Gestion des trajets");
        printf("1. Ajouter un trajet\n2. Lister les trajets\n"
               "3. Supprimer un trajet\n0. Retour\n");
        int saisie = lire_entier("Votre choix : ", &choix);
        if (saisie == 0) {
            return;
        }
        if (saisie < 0) {
            continue;
        }
        if (choix == 0) {
            return;
        } else if (choix == 1) {
            int depart;
            int arrivee;
            double distance;
            afficher_lieux(donnees);
            int resultat = lire_entier("ID du lieu de depart : ", &depart);
            if (resultat == 0) {
                return;
            }
            if (resultat < 0) {
                continue;
            }
            resultat = lire_entier("ID du lieu d'arrivee : ", &arrivee);
            if (resultat == 0) {
                return;
            }
            if (resultat < 0) {
                continue;
            }
            if (donnees_index_lieu(donnees, depart) < 0) {
                printf("%sLe lieu de depart n'existe pas.%s\n",
                       code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
                continue;
            }
            if (donnees_index_lieu(donnees, arrivee) < 0) {
                printf("%sLe lieu d'arrivee n'existe pas.%s\n",
                       code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
                continue;
            }
            if (depart == arrivee) {
                printf("%sUn lieu ne peut pas etre relie a lui-meme.%s\n",
                       code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
                continue;
            }
            if (donnees_connexion_existe(donnees, depart, arrivee)) {
                printf("%sUn trajet existe deja entre ces deux lieux.%s\n",
                       code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
                continue;
            }
            resultat = lire_distance("Distance en kilometres (ex. 4.5) : ",
                                     &distance);
            if (resultat == 0) {
                return;
            }
            if (resultat < 0) {
                continue;
            }
            int id;
            if (donnees_ajouter_trajet(donnees, depart, arrivee, distance, &id)) {
                printf("%sTrajet ajoute (ID %d).%s\n", code_couleur(COULEUR_SUCCES),
                       id, code_couleur(COULEUR_NORMAL));
            } else {
                printf("%sImpossible d'ajouter le trajet (memoire ou ID indisponible).%s\n",
                       code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
            }
        } else if (choix == 2) {
            afficher_trajets(donnees);
        } else if (choix == 3) {
            afficher_trajets(donnees);
            int id;
            int resultat = lire_entier("ID du trajet a supprimer : ", &id);
            if (resultat == 0) {
                return;
            }
            if (resultat < 0) {
                continue;
            }
            int existe = 0;
            for (size_t i = 0; i < donnees->nombreTrajets; ++i) {
                if (donnees->trajets[i].id == id) {
                    existe = 1;
                    break;
                }
            }
            if (!existe) {
                printf("%sCe trajet n'existe pas.%s\n",
                       code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
            } else if (confirmer("Confirmer la suppression ? (o/N) : ")) {
                donnees_supprimer_trajet(donnees, id);
                printf("%sTrajet supprime.%s\n", code_couleur(COULEUR_SUCCES),
                       code_couleur(COULEUR_NORMAL));
            } else {
                printf("Suppression annulee.\n");
            }
        } else {
            printf("%sChoix invalide. Choisissez une option du menu.%s\n",
                   code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
        }
    }
}

static int demander_deux_lieux(const Donnees *donnees, int *depart, int *arrivee)
{
    afficher_lieux(donnees);
    int resultat = lire_entier("ID du lieu de depart : ", depart);
    if (resultat <= 0) {
        return resultat;
    }
    resultat = lire_entier("ID du lieu d'arrivee : ", arrivee);
    if (resultat <= 0) {
        return resultat;
    }
    if (donnees_index_lieu(donnees, *depart) < 0 ||
        donnees_index_lieu(donnees, *arrivee) < 0) {
        printf("%sUn des lieux n'existe pas. Utilisez un ID de la liste.%s\n",
               code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
        return -1;
    }
    return 1;
}

static void calculer_plus_court(const Donnees *donnees)
{
    int depart;
    int arrivee;
    int resultat = demander_deux_lieux(donnees, &depart, &arrivee);
    if (resultat <= 0) {
        return;
    }
    size_t *chemin = NULL;
    size_t longueur = 0;
    double distance = 0.0;
    char erreur[GPS_ERREUR_MAX];
    resultat = graphe_plus_court_chemin(donnees, depart, arrivee, &chemin,
                                        &longueur, &distance, erreur,
                                        sizeof(erreur));
    if (resultat < 0) {
        printf("%sErreur : %s%s\n", code_couleur(COULEUR_ERREUR), erreur,
               code_couleur(COULEUR_NORMAL));
    } else if (resultat == 0) {
        printf("%sAucun itineraire ne relie ces deux lieux.%s\n",
               code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
    } else {
        printf("\n%sPlus court chemin :%s\n", code_couleur(COULEUR_ACCENT),
               code_couleur(COULEUR_NORMAL));
        for (size_t i = 0; i < longueur; ++i) {
            printf("%s%s", i == 0 ? "  " : " -> ",
                   donnees->lieux[chemin[i]].nom);
        }
        printf("\nDistance totale : %.2f km\n", distance);
    }
    free(chemin);
}

static void afficher_itineraire(const Donnees *donnees, const size_t *indices,
                                size_t longueur, double distanceKm,
                                void *contexte)
{
    size_t *numero = contexte;
    ++*numero;
    printf("  %3lu. ", (unsigned long)*numero);
    for (size_t i = 0; i < longueur; ++i) {
        printf("%s%s", i == 0 ? "" : " -> ",
               donnees->lieux[indices[i]].nom);
    }
    printf(" (%.2f km)\n", distanceKm);
}

static void explorer_itineraires(const Donnees *donnees)
{
    int depart;
    int arrivee;
    int resultat = demander_deux_lieux(donnees, &depart, &arrivee);
    if (resultat <= 0) {
        return;
    }
    size_t numero = 0;
    int plusDeResultats = 0;
    char erreur[GPS_ERREUR_MAX];
    resultat = graphe_explorer(donnees, depart, arrivee, afficher_itineraire,
                               &numero, &plusDeResultats, erreur, sizeof(erreur));
    if (resultat < 0) {
        printf("%sErreur : %s%s\n", code_couleur(COULEUR_ERREUR), erreur,
               code_couleur(COULEUR_NORMAL));
    } else if (resultat == 0) {
        printf("Aucun itineraire simple entre ces deux lieux.\n");
    } else if (plusDeResultats) {
        printf("Affichage limite a %d itineraires; il en existe au moins un autre.\n",
               GPS_RESULTATS_MAX);
    } else {
        printf("%d itineraire(s) affiche(s).\n", resultat);
    }
}

static void afficher_menu(void)
{
    printf("\n%s+--------------------------------------+\n"
           "|             MINI GPS                 |\n"
           "+--------------------------------------+\n%s",
           code_couleur(COULEUR_TITRE), code_couleur(COULEUR_NORMAL));
    printf("1. Gerer les lieux\n2. Gerer les trajets\n"
           "3. Calculer le plus court chemin\n4. Explorer les itineraires\n"
           "5. Sauvegarder maintenant\n0. Quitter\n");
}

void interface_lancer(Donnees *donnees, int sauvegardeAutomatiqueAutorisee)
{
    couleursActives = getenv("NO_COLOR") == NULL;
    for (;;) {
        int choix;
        afficher_menu();
        int saisie = lire_entier("Votre choix : ", &choix);
        if (saisie == 0) {
            choix = 0;
        } else if (saisie < 0) {
            continue;
        }
        switch (choix) {
        case 1:
            gerer_lieux(donnees);
            break;
        case 2:
            gerer_trajets(donnees);
            break;
        case 3:
            calculer_plus_court(donnees);
            break;
        case 4:
            explorer_itineraires(donnees);
            break;
        case 5:
            if (fichier_sauvegarder("gps_data.txt", donnees)) {
                printf("%sReseau sauvegarde dans gps_data.txt.%s\n",
                       code_couleur(COULEUR_SUCCES), code_couleur(COULEUR_NORMAL));
            }
            break;
        case 0:
            if (sauvegardeAutomatiqueAutorisee) {
                if (fichier_sauvegarder("gps_data.txt", donnees)) {
                    printf("%sReseau sauvegarde. A bientot !%s\n",
                           code_couleur(COULEUR_SUCCES), code_couleur(COULEUR_NORMAL));
                }
            } else {
                printf("Fermeture sans sauvegarde automatique pour proteger le fichier.\n");
            }
            return;
        default:
            printf("%sChoix invalide. Choisissez une option du menu.%s\n",
                   code_couleur(COULEUR_ERREUR), code_couleur(COULEUR_NORMAL));
            break;
        }
    }
}
