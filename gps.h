#ifndef GPS_H
#define GPS_H

#include <stddef.h>

#define GPS_NOM_MAX 80
#define GPS_RESULTATS_MAX 100
#define GPS_ERREUR_MAX 160

typedef struct {
    int id;
    char nom[GPS_NOM_MAX + 1];
} Lieu;

typedef struct {
    int id;
    int departId;
    int arriveeId;
    double distanceKm;
} Trajet;

/* Un noeud represente une destination voisine dans la liste d'adjacence. */
typedef struct NoeudAdj {
    size_t destination;
    double distanceKm;
    struct NoeudAdj *suivant;
} NoeudAdj;

/* Les tableaux sont les donnees permanentes; le graphe est temporaire. */
typedef struct {
    Lieu *lieux;
    size_t nombreLieux;
    size_t capaciteLieux;
    Trajet *trajets;
    size_t nombreTrajets;
    size_t capaciteTrajets;
    long long prochainLieuId;
    long long prochainTrajetId;
} Donnees;

typedef void (*AfficherChemin)(const Donnees *donnees,
                               const size_t *indices,
                               size_t longueur,
                               double distanceKm,
                               void *contexte);

void donnees_initialiser(Donnees *donnees);
void donnees_liberer(Donnees *donnees);
int donnees_creer_demo(Donnees *donnees);

int donnees_index_lieu(const Donnees *donnees, int id);
int donnees_nom_existe(const Donnees *donnees, const char *nom);
int donnees_connexion_existe(const Donnees *donnees, int lieuA, int lieuB);
int donnees_ajouter_lieu(Donnees *donnees, const char *nom, int *nouvelId);
int donnees_ajouter_lieu_id(Donnees *donnees, int id, const char *nom);
int donnees_supprimer_lieu(Donnees *donnees, int id);
int donnees_ajouter_trajet(Donnees *donnees, int departId, int arriveeId,
                           double distanceKm, int *nouvelId);
int donnees_ajouter_trajet_id(Donnees *donnees, int id, int departId,
                              int arriveeId, double distanceKm);
int donnees_supprimer_trajet(Donnees *donnees, int id);

int graphe_plus_court_chemin(const Donnees *donnees, int departId,
                             int arriveeId, size_t **indicesChemin,
                             size_t *longueur, double *distanceKm,
                             char *erreur, size_t tailleErreur);
int graphe_explorer(const Donnees *donnees, int departId, int arriveeId,
                    AfficherChemin afficher, void *contexte, int *plusDeResultats,
                    char *erreur, size_t tailleErreur);

/* Retourne 1 si charge, 0 si le fichier n'existe pas, -1 en cas d'erreur. */
int fichier_charger(const char *nomFichier, Donnees *donnees);
int fichier_sauvegarder(const char *nomFichier, const Donnees *donnees);

void interface_lancer(Donnees *donnees, int sauvegardeAutomatiqueAutorisee);

#endif
