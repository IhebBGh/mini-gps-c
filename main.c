#include "gps.h"

#include <stdio.h>

int main(void)
{
    Donnees donnees;
    donnees_initialiser(&donnees);

    int resultatChargement = fichier_charger("gps_data.txt", &donnees);
    int sauvegardeAutomatiqueAutorisee = resultatChargement >= 0;

    if (resultatChargement == 0) {
        printf("Aucune sauvegarde trouvee : creation du reseau de demonstration.\n");
        if (!donnees_creer_demo(&donnees)) {
            fprintf(stderr, "Erreur : impossible de creer le reseau de demonstration.\n");
            donnees_liberer(&donnees);
            return 1;
        }
    } else if (resultatChargement == 1) {
        printf("Sauvegarde chargee depuis gps_data.txt.\n");
    } else {
        printf("Le programme continue avec un reseau vide. La sauvegarde automatique "
               "est desactivee pour proteger le fichier existant.\n");
    }

    interface_lancer(&donnees, sauvegardeAutomatiqueAutorisee);
    donnees_liberer(&donnees);
    return 0;
}
