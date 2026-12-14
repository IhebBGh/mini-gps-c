#include "gps.h"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int assurer_capacite_lieux(Donnees *donnees)
{
    if (donnees->nombreLieux < donnees->capaciteLieux) {
        return 1;
    }
    size_t nouvelleCapacite = donnees->capaciteLieux == 0
                                  ? 4
                                  : donnees->capaciteLieux * 2;
    if (nouvelleCapacite < donnees->capaciteLieux ||
        nouvelleCapacite > (size_t)-1 / sizeof(*donnees->lieux)) {
        return 0;
    }
    Lieu *nouveauxLieux =
        realloc(donnees->lieux, nouvelleCapacite * sizeof(*donnees->lieux));
    if (nouveauxLieux == NULL) {
        return 0;
    }
    donnees->lieux = nouveauxLieux;
    donnees->capaciteLieux = nouvelleCapacite;
    return 1;
}

static int assurer_capacite_trajets(Donnees *donnees)
{
    if (donnees->nombreTrajets < donnees->capaciteTrajets) {
        return 1;
    }
    size_t nouvelleCapacite = donnees->capaciteTrajets == 0
                                  ? 4
                                  : donnees->capaciteTrajets * 2;
    if (nouvelleCapacite < donnees->capaciteTrajets ||
        nouvelleCapacite > (size_t)-1 / sizeof(*donnees->trajets)) {
        return 0;
    }
    Trajet *nouveauxTrajets = realloc(
        donnees->trajets, nouvelleCapacite * sizeof(*donnees->trajets));
    if (nouveauxTrajets == NULL) {
        return 0;
    }
    donnees->trajets = nouveauxTrajets;
    donnees->capaciteTrajets = nouvelleCapacite;
    return 1;
}

void donnees_initialiser(Donnees *donnees)
{
    donnees->lieux = NULL;
    donnees->nombreLieux = 0;
    donnees->capaciteLieux = 0;
    donnees->trajets = NULL;
    donnees->nombreTrajets = 0;
    donnees->capaciteTrajets = 0;
    donnees->prochainLieuId = 1;
    donnees->prochainTrajetId = 1;
}

void donnees_liberer(Donnees *donnees)
{
    free(donnees->lieux);
    free(donnees->trajets);
    donnees_initialiser(donnees);
}

int donnees_index_lieu(const Donnees *donnees, int id)
{
    for (size_t i = 0; i < donnees->nombreLieux; ++i) {
        if (donnees->lieux[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

static int nom_valide(const char *nom)
{
    size_t longueur;
    if (nom == NULL) {
        return 0;
    }
    longueur = strlen(nom);
    if (longueur == 0 || longueur > GPS_NOM_MAX) {
        return 0;
    }
    for (size_t i = 0; i < longueur; ++i) {
        if (nom[i] == '|' || nom[i] == '\n' || nom[i] == '\r') {
            return 0;
        }
    }
    return 1;
}

static int noms_identiques(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

int donnees_nom_existe(const Donnees *donnees, const char *nom)
{
    for (size_t i = 0; i < donnees->nombreLieux; ++i) {
        if (noms_identiques(donnees->lieux[i].nom, nom)) {
            return 1;
        }
    }
    return 0;
}

int donnees_connexion_existe(const Donnees *donnees, int lieuA, int lieuB)
{
    for (size_t i = 0; i < donnees->nombreTrajets; ++i) {
        const Trajet *trajet = &donnees->trajets[i];
        if ((trajet->departId == lieuA && trajet->arriveeId == lieuB) ||
            (trajet->departId == lieuB && trajet->arriveeId == lieuA)) {
            return 1;
        }
    }
    return 0;
}

int donnees_ajouter_lieu_id(Donnees *donnees, int id, const char *nom)
{
    if (id <= 0 || !nom_valide(nom) || donnees->nombreLieux >= (size_t)INT_MAX ||
        donnees_index_lieu(donnees, id) >= 0 || !assurer_capacite_lieux(donnees)) {
        return 0;
    }
    if (donnees_nom_existe(donnees, nom)) {
        return 0;
    }

    Lieu *lieu = &donnees->lieux[donnees->nombreLieux++];
    lieu->id = id;
    memcpy(lieu->nom, nom, strlen(nom) + 1);
    if ((long long)id >= donnees->prochainLieuId) {
        donnees->prochainLieuId = (long long)id + 1;
    }
    return 1;
}

int donnees_ajouter_lieu(Donnees *donnees, const char *nom, int *nouvelId)
{
    if (donnees->prochainLieuId > INT_MAX ||
        !donnees_ajouter_lieu_id(donnees, (int)donnees->prochainLieuId, nom)) {
        return 0;
    }
    if (nouvelId != NULL) {
        *nouvelId = (int)(donnees->prochainLieuId - 1);
    }
    return 1;
}

int donnees_supprimer_lieu(Donnees *donnees, int id)
{
    int index = donnees_index_lieu(donnees, id);
    if (index < 0) {
        return 0;
    }

    size_t ecriture = 0;
    for (size_t lecture = 0; lecture < donnees->nombreTrajets; ++lecture) {
        Trajet trajet = donnees->trajets[lecture];
        if (trajet.departId != id && trajet.arriveeId != id) {
            donnees->trajets[ecriture++] = trajet;
        }
    }
    donnees->nombreTrajets = ecriture;

    size_t indexLieu = (size_t)index;
    for (size_t i = indexLieu + 1; i < donnees->nombreLieux; ++i) {
        donnees->lieux[i - 1] = donnees->lieux[i];
    }
    --donnees->nombreLieux;
    return 1;
}

int donnees_ajouter_trajet_id(Donnees *donnees, int id, int departId,
                              int arriveeId, double distanceKm)
{
    if (id <= 0 || departId == arriveeId || departId <= 0 || arriveeId <= 0 ||
        donnees_index_lieu(donnees, departId) < 0 ||
        donnees_index_lieu(donnees, arriveeId) < 0 ||
        !(distanceKm > 0.0) || !isfinite(distanceKm) ||
        donnees->nombreTrajets >= (size_t)INT_MAX ||
        !assurer_capacite_trajets(donnees)) {
        return 0;
    }
    if (donnees_connexion_existe(donnees, departId, arriveeId)) {
        return 0;
    }
    for (size_t i = 0; i < donnees->nombreTrajets; ++i) {
        if (donnees->trajets[i].id == id) {
            return 0;
        }
    }

    Trajet *trajet = &donnees->trajets[donnees->nombreTrajets++];
    trajet->id = id;
    trajet->departId = departId;
    trajet->arriveeId = arriveeId;
    trajet->distanceKm = distanceKm;
    if ((long long)id >= donnees->prochainTrajetId) {
        donnees->prochainTrajetId = (long long)id + 1;
    }
    return 1;
}

int donnees_ajouter_trajet(Donnees *donnees, int departId, int arriveeId,
                           double distanceKm, int *nouvelId)
{
    if (donnees->prochainTrajetId > INT_MAX ||
        !donnees_ajouter_trajet_id(donnees, (int)donnees->prochainTrajetId,
                                   departId, arriveeId, distanceKm)) {
        return 0;
    }
    if (nouvelId != NULL) {
        *nouvelId = (int)(donnees->prochainTrajetId - 1);
    }
    return 1;
}

int donnees_supprimer_trajet(Donnees *donnees, int id)
{
    for (size_t i = 0; i < donnees->nombreTrajets; ++i) {
        if (donnees->trajets[i].id == id) {
            for (size_t j = i + 1; j < donnees->nombreTrajets; ++j) {
                donnees->trajets[j - 1] = donnees->trajets[j];
            }
            --donnees->nombreTrajets;
            return 1;
        }
    }
    return 0;
}

int donnees_creer_demo(Donnees *donnees)
{
    static const char *noms[] = {
        "Port-Lumiere", "Val-des-Pins", "Mont-Rouge", "Lac-Bleu", "Bois-Joli"
    };
    static const struct {
        int depart;
        int arrivee;
        double distance;
    } trajets[] = {
        {1, 2, 4.5}, {1, 3, 10.0}, {2, 3, 3.0}, {2, 4, 8.0},
        {3, 4, 2.5}, {3, 5, 6.0}, {4, 5, 3.5}
    };

    for (size_t i = 0; i < sizeof(noms) / sizeof(noms[0]); ++i) {
        if (!donnees_ajouter_lieu(donnees, noms[i], NULL)) {
            return 0;
        }
    }
    for (size_t i = 0; i < sizeof(trajets) / sizeof(trajets[0]); ++i) {
        if (!donnees_ajouter_trajet(donnees, trajets[i].depart,
                                    trajets[i].arrivee, trajets[i].distance,
                                    NULL)) {
            return 0;
        }
    }
    return 1;
}
