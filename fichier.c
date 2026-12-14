#include "gps.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIGNE_MAX 512

static int lire_entier_positif(const char *texte, int *valeur)
{
    char *fin;
    errno = 0;
    long nombre = strtol(texte, &fin, 10);
    if (errno != 0 || texte == fin || *fin != '\0' || nombre <= 0 ||
        nombre > INT_MAX) {
        return 0;
    }
    *valeur = (int)nombre;
    return 1;
}

static int lire_distance(const char *texte, double *distance)
{
    char *fin;
    errno = 0;
    double valeur = strtod(texte, &fin);
    if (errno != 0 || texte == fin || *fin != '\0' ||
        !(valeur > 0.0) || !isfinite(valeur)) {
        return 0;
    }
    *distance = valeur;
    return 1;
}

static int lire_ligne_donnees(FILE *fichier, char *ligne, size_t taille,
                              size_t *numeroLigne)
{
    if (fgets(ligne, (int)taille, fichier) == NULL) {
        return 0;
    }
    ++*numeroLigne;
    size_t longueur = strlen(ligne);
    if (longueur > 0 && ligne[longueur - 1] != '\n' && !feof(fichier)) {
        int caractere;
        while ((caractere = fgetc(fichier)) != '\n' && caractere != EOF) {
        }
        return -1;
    }
    if (longueur > 0 && ligne[longueur - 1] == '\n') {
        ligne[--longueur] = '\0';
    }
    if (longueur > 0 && ligne[longueur - 1] == '\r') {
        ligne[longueur - 1] = '\0';
    }
    return 1;
}

static int erreur_fichier(const char *nomFichier, const char *detail,
                          size_t numeroLigne)
{
    if (numeroLigne > 0) {
        fprintf(stderr, "Erreur dans %s, ligne %lu : %s\n", nomFichier,
                (unsigned long)numeroLigne, detail);
    } else {
        fprintf(stderr, "Erreur avec %s : %s\n", nomFichier, detail);
    }
    return -1;
}

int fichier_charger(const char *nomFichier, Donnees *donnees)
{
    FILE *fichier = fopen(nomFichier, "r");
    if (fichier == NULL) {
        if (errno == ENOENT) {
            return 0;
        }
        perror(nomFichier);
        return -1;
    }

    Donnees temporaire;
    donnees_initialiser(&temporaire);
    char ligne[LIGNE_MAX];
    size_t numeroLigne = 0;
    int statut = 1;
    int lecture;

    while ((lecture = lire_ligne_donnees(fichier, ligne, sizeof(ligne),
                                         &numeroLigne)) != 0) {
        if (lecture < 0) {
            statut = erreur_fichier(nomFichier, "ligne trop longue", numeroLigne);
            break;
        }
        if (ligne[0] == '\0') {
            statut = erreur_fichier(nomFichier, "ligne vide inattendue", numeroLigne);
            break;
        }

        char *type = ligne;
        char *premier = strchr(type, '|');
        if (premier == NULL) {
            statut = erreur_fichier(nomFichier, "format de ligne invalide",
                                    numeroLigne);
            break;
        }
        *premier++ = '\0';

        if (strcmp(type, "L") == 0) {
            char *separateur = strchr(premier, '|');
            int id;
            if (separateur == NULL) {
                statut = erreur_fichier(nomFichier, "lieu mal forme", numeroLigne);
                break;
            }
            *separateur++ = '\0';
            if (strchr(separateur, '|') != NULL ||
                !lire_entier_positif(premier, &id) ||
                !donnees_ajouter_lieu_id(&temporaire, id, separateur)) {
                statut = erreur_fichier(
                    nomFichier,
                    "lieu invalide (ID, nom ou doublon)", numeroLigne);
                break;
            }
        } else if (strcmp(type, "T") == 0) {
            char *champs[4];
            char *debut = premier;
            int bienForme = 1;
            for (size_t i = 0; i < 3; ++i) {
                char *separateur = strchr(debut, '|');
                if (separateur == NULL) {
                    bienForme = 0;
                    break;
                }
                *separateur = '\0';
                champs[i] = debut;
                debut = separateur + 1;
            }
            champs[3] = debut;
            int id;
            int depart;
            int arrivee;
            double distanceKm;
            if (!bienForme || strchr(champs[3], '|') != NULL ||
                !lire_entier_positif(champs[0], &id) ||
                !lire_entier_positif(champs[1], &depart) ||
                !lire_entier_positif(champs[2], &arrivee) ||
                !lire_distance(champs[3], &distanceKm) ||
                !donnees_ajouter_trajet_id(&temporaire, id, depart, arrivee,
                                           distanceKm)) {
                statut = erreur_fichier(
                    nomFichier,
                    "trajet invalide (ID, lieux, distance ou doublon)",
                    numeroLigne);
                break;
            }
        } else {
            statut = erreur_fichier(nomFichier, "type de ligne inconnu",
                                    numeroLigne);
            break;
        }
    }

    if (statut == 1 && ferror(fichier)) {
        perror(nomFichier);
        statut = -1;
    }
    if (fclose(fichier) != 0 && statut == 1) {
        perror(nomFichier);
        statut = -1;
    }
    if (statut == 1) {
        donnees_liberer(donnees);
        *donnees = temporaire;
    } else {
        donnees_liberer(&temporaire);
    }
    return statut;
}

int fichier_sauvegarder(const char *nomFichier, const Donnees *donnees)
{
    FILE *fichier = fopen(nomFichier, "w");
    if (fichier == NULL) {
        perror(nomFichier);
        return 0;
    }
    int succes = 1;
    for (size_t i = 0; i < donnees->nombreLieux; ++i) {
        if (fprintf(fichier, "L|%d|%s\n", donnees->lieux[i].id,
                    donnees->lieux[i].nom) < 0) {
            succes = 0;
            break;
        }
    }
    for (size_t i = 0; succes && i < donnees->nombreTrajets; ++i) {
        const Trajet *trajet = &donnees->trajets[i];
        if (fprintf(fichier, "T|%d|%d|%d|%.17g\n", trajet->id,
                    trajet->departId, trajet->arriveeId,
                    trajet->distanceKm) < 0) {
            succes = 0;
        }
    }
    if (fclose(fichier) != 0) {
        succes = 0;
    }
    if (!succes) {
        fprintf(stderr, "Erreur : ecriture incomplete dans %s.\n", nomFichier);
    }
    return succes;
}
