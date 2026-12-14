#include "gps.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    NoeudAdj **listes;
    size_t nombreLieux;
} Graphe;

static void definir_erreur(char *erreur, size_t taille, const char *message)
{
    if (erreur != NULL && taille > 0) {
        snprintf(erreur, taille, "%s", message);
    }
}

static void graphe_liberer(Graphe *graphe)
{
    if (graphe->listes != NULL) {
        for (size_t i = 0; i < graphe->nombreLieux; ++i) {
            NoeudAdj *noeud = graphe->listes[i];
            while (noeud != NULL) {
                NoeudAdj *suivant = noeud->suivant;
                free(noeud);
                noeud = suivant;
            }
        }
    }
    free(graphe->listes);
    graphe->listes = NULL;
    graphe->nombreLieux = 0;
}

static int ajouter_voisin(Graphe *graphe, size_t depart, size_t destination,
                          double distanceKm)
{
    NoeudAdj *noeud = malloc(sizeof(*noeud));
    if (noeud == NULL) {
        return 0;
    }
    noeud->destination = destination;
    noeud->distanceKm = distanceKm;
    noeud->suivant = graphe->listes[depart];
    graphe->listes[depart] = noeud;
    return 1;
}

static int graphe_construire(const Donnees *donnees, Graphe *graphe)
{
    graphe->listes = NULL;
    graphe->nombreLieux = donnees->nombreLieux;
    if (donnees->nombreLieux == 0) {
        return 1;
    }
    if (donnees->nombreLieux > (size_t)-1 / sizeof(*graphe->listes)) {
        return 0;
    }
    graphe->listes = calloc(donnees->nombreLieux, sizeof(*graphe->listes));
    if (graphe->listes == NULL) {
        return 0;
    }
    for (size_t i = 0; i < donnees->nombreTrajets; ++i) {
        const Trajet *trajet = &donnees->trajets[i];
        int depart = donnees_index_lieu(donnees, trajet->departId);
        int arrivee = donnees_index_lieu(donnees, trajet->arriveeId);
        if (depart < 0 || arrivee < 0 ||
            !ajouter_voisin(graphe, (size_t)depart, (size_t)arrivee,
                            trajet->distanceKm) ||
            !ajouter_voisin(graphe, (size_t)arrivee, (size_t)depart,
                            trajet->distanceKm)) {
            graphe_liberer(graphe);
            return 0;
        }
    }
    return 1;
}

int graphe_plus_court_chemin(const Donnees *donnees, int departId,
                             int arriveeId, size_t **indicesChemin,
                             size_t *longueur, double *distanceKm,
                             char *erreur, size_t tailleErreur)
{
    Graphe graphe;
    int depart = donnees_index_lieu(donnees, departId);
    int arrivee = donnees_index_lieu(donnees, arriveeId);
    *indicesChemin = NULL;
    *longueur = 0;

    if (depart < 0 || arrivee < 0) {
        definir_erreur(erreur, tailleErreur, "Un des lieux indique n'existe pas.");
        return -1;
    }
    if (!graphe_construire(donnees, &graphe)) {
        definir_erreur(erreur, tailleErreur,
                       "Memoire insuffisante ou donnees de trajets incoherentes.");
        return -1;
    }
    if (graphe.nombreLieux == 0 ||
        graphe.nombreLieux > (size_t)-1 / sizeof(double) ||
        graphe.nombreLieux > (size_t)-1 / sizeof(size_t)) {
        graphe_liberer(&graphe);
        definir_erreur(erreur, tailleErreur, "Taille du reseau invalide.");
        return -1;
    }

    double *distances = malloc(graphe.nombreLieux * sizeof(*distances));
    size_t *predecesseurs = malloc(graphe.nombreLieux * sizeof(*predecesseurs));
    unsigned char *visites = calloc(graphe.nombreLieux, sizeof(*visites));
    if (distances == NULL || predecesseurs == NULL || visites == NULL) {
        free(distances);
        free(predecesseurs);
        free(visites);
        graphe_liberer(&graphe);
        definir_erreur(erreur, tailleErreur, "Memoire insuffisante pour Dijkstra.");
        return -1;
    }

    for (size_t i = 0; i < graphe.nombreLieux; ++i) {
        distances[i] = DBL_MAX;
        predecesseurs[i] = (size_t)-1;
    }
    distances[depart] = 0.0;

    for (size_t etape = 0; etape < graphe.nombreLieux; ++etape) {
        size_t courant = (size_t)-1;
        for (size_t i = 0; i < graphe.nombreLieux; ++i) {
            if (!visites[i] && distances[i] < DBL_MAX &&
                (courant == (size_t)-1 || distances[i] < distances[courant])) {
                courant = i;
            }
        }
        if (courant == (size_t)-1) {
            break;
        }
        if (courant == (size_t)arrivee) {
            break;
        }
        visites[courant] = 1;

        for (NoeudAdj *voisin = graphe.listes[courant]; voisin != NULL;
             voisin = voisin->suivant) {
            if (distances[courant] <= DBL_MAX - voisin->distanceKm) {
                double candidate = distances[courant] + voisin->distanceKm;
                if (candidate < distances[voisin->destination]) {
                    distances[voisin->destination] = candidate;
                    predecesseurs[voisin->destination] = courant;
                }
            }
        }
    }

    if (distances[arrivee] == DBL_MAX) {
        free(distances);
        free(predecesseurs);
        free(visites);
        graphe_liberer(&graphe);
        return 0;
    }

    size_t *chemin = malloc(graphe.nombreLieux * sizeof(*chemin));
    if (chemin == NULL) {
        free(distances);
        free(predecesseurs);
        free(visites);
        graphe_liberer(&graphe);
        definir_erreur(erreur, tailleErreur, "Memoire insuffisante pour le resultat.");
        return -1;
    }
    size_t taille = 0;
    size_t courant = (size_t)arrivee;
    while (courant != (size_t)-1 && taille < graphe.nombreLieux) {
        chemin[taille++] = courant;
        if (courant == (size_t)depart) {
            break;
        }
        courant = predecesseurs[courant];
    }
    if (taille == 0 || chemin[taille - 1] != (size_t)depart) {
        free(chemin);
        free(distances);
        free(predecesseurs);
        free(visites);
        graphe_liberer(&graphe);
        definir_erreur(erreur, tailleErreur, "Impossible de reconstruire le chemin.");
        return -1;
    }
    for (size_t i = 0; i < taille / 2; ++i) {
        size_t temporaire = chemin[i];
        chemin[i] = chemin[taille - 1 - i];
        chemin[taille - 1 - i] = temporaire;
    }

    *indicesChemin = chemin;
    *longueur = taille;
    *distanceKm = distances[arrivee];
    free(distances);
    free(predecesseurs);
    free(visites);
    graphe_liberer(&graphe);
    return 1;
}

typedef struct {
    const Donnees *donnees;
    const Graphe *graphe;
    size_t arrivee;
    size_t *chemin;
    unsigned char *visites;
    size_t resultatsAffiches;
    int plusDeResultats;
    AfficherChemin afficher;
    void *contexte;
} Exploration;

static void explorer_recursif(Exploration *exploration, size_t courant,
                              size_t longueur, double distanceKm)
{
    if (exploration->plusDeResultats) {
        return;
    }
    if (courant == exploration->arrivee) {
        if (exploration->resultatsAffiches == GPS_RESULTATS_MAX) {
            exploration->plusDeResultats = 1;
            return;
        }
        exploration->afficher(exploration->donnees, exploration->chemin,
                              longueur, distanceKm, exploration->contexte);
        ++exploration->resultatsAffiches;
        return;
    }

    exploration->visites[courant] = 1;
    for (NoeudAdj *voisin = exploration->graphe->listes[courant];
         voisin != NULL && !exploration->plusDeResultats;
         voisin = voisin->suivant) {
        if (!exploration->visites[voisin->destination]) {
            exploration->chemin[longueur] = voisin->destination;
            explorer_recursif(exploration, voisin->destination, longueur + 1,
                              distanceKm + voisin->distanceKm);
        }
    }
    exploration->visites[courant] = 0;
}

int graphe_explorer(const Donnees *donnees, int departId, int arriveeId,
                    AfficherChemin afficher, void *contexte, int *plusDeResultats,
                    char *erreur, size_t tailleErreur)
{
    Graphe graphe;
    int depart = donnees_index_lieu(donnees, departId);
    int arrivee = donnees_index_lieu(donnees, arriveeId);
    *plusDeResultats = 0;
    if (depart < 0 || arrivee < 0) {
        definir_erreur(erreur, tailleErreur, "Un des lieux indique n'existe pas.");
        return -1;
    }
    if (afficher == NULL) {
        definir_erreur(erreur, tailleErreur, "Affichage des itineraires indisponible.");
        return -1;
    }
    if (!graphe_construire(donnees, &graphe)) {
        definir_erreur(erreur, tailleErreur,
                       "Memoire insuffisante ou donnees de trajets incoherentes.");
        return -1;
    }

    size_t *chemin = malloc(graphe.nombreLieux * sizeof(*chemin));
    unsigned char *visites = calloc(graphe.nombreLieux, sizeof(*visites));
    if (chemin == NULL || visites == NULL) {
        free(chemin);
        free(visites);
        graphe_liberer(&graphe);
        definir_erreur(erreur, tailleErreur,
                       "Memoire insuffisante pour explorer les itineraires.");
        return -1;
    }
    Exploration exploration = {
        donnees, &graphe, (size_t)arrivee, chemin, visites, 0, 0, afficher, contexte
    };
    chemin[0] = (size_t)depart;
    explorer_recursif(&exploration, (size_t)depart, 1, 0.0);

    free(chemin);
    free(visites);
    graphe_liberer(&graphe);
    *plusDeResultats = exploration.plusDeResultats;
    return (int)exploration.resultatsAffiches;
}
