# Mini GPS

Mini GPS est un petit simulateur pedagogique en C11. Il gere un reseau fictif
de lieux et de trajets; il n'utilise ni carte reelle, ni service de localisation.

## Compiler et lancer

Dans le terminal integre de VS Code, a la racine du dossier :

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic main.c donnees.c graphe.c fichier.c interface.c -o gps.exe
./gps.exe
```

Sous PowerShell, lancer le programme avec :

```powershell
.\gps.exe
```

Pour Code Runner, ouvrir `main.c` puis choisir **Run Code**. Le reglage du
workspace appelle `run.bat`, qui compile tous les modules avant de lancer Mini GPS.
On peut aussi choisir **Terminal > Run Task > Lancer Mini GPS**.

## Etapes de construction et fichiers

1. `gps.h` definit les structures partagees et les fonctions du projet.
   `Lieu` contient un identifiant et un nom; `Trajet` contient un identifiant,
   les deux lieux relies et la distance. `Donnees` contient les deux tableaux
   dynamiques, agrandis avec `realloc`.
2. `donnees.c` gere l'ajout, la recherche par identifiant, les suppressions et
   le reseau de demonstration. Les noms de lieux identiques sans tenir compte
   des majuscules sont refuses. Supprimer un lieu supprime aussi ses trajets.
3. `graphe.c` construit temporairement une liste d'adjacence chainee a partir
   des tableaux. Chaque `NoeudAdj` represente un voisin et une distance; ces
   listes sont liberees a la fin de chaque calcul. Dijkstra trouve le chemin de
   distance minimale. Une exploration en profondeur recursive enumere les
   chemins simples (un lieu ne peut pas etre visite deux fois dans le meme chemin).
4. `fichier.c` lit et ecrit `gps_data.txt`. Le format texte utilise une ligne
   par element : `L|id|nom` pour un lieu, puis `T|id|depart|arrivee|km` pour
   un trajet. Les noms peuvent contenir des espaces, mais pas le separateur `|`.
   Le chargement est valide avant de remplacer les donnees en memoire.
5. `interface.c` contient les menus francais, les validations de saisie et
   l'affichage avec couleurs ANSI. Definir la variable d'environnement
   `NO_COLOR` desactive les couleurs.
6. `main.c` charge le fichier au demarrage ou cree le reseau de demonstration,
   lance le menu, puis libere la memoire.

Les trajets sont **a deux sens** : un trajet entre A et B autorise les parcours
A vers B et B vers A, a la meme distance. Les distances doivent etre strictement
positives. Cette contrainte est necessaire pour le modele choisi et l'algorithme
de Dijkstra.

L'exploration affiche au maximum 100 chemins. Si un 101e chemin est trouve,
l'application indique qu'il existe d'autres resultats.

## Essais manuels rapides

1. Lancer sans `gps_data.txt` : les cinq lieux de demonstration apparaissent.
2. Choisir une option de menu invalide, puis verifier que le menu revient.
3. Dans les lieux, lister, chercher `mont`, ajouter un lieu, puis annuler une
   suppression et la confirmer une seconde fois.
4. Ajouter un trajet avec une distance nulle, un ID absent, les memes lieux,
   puis un doublon : chacun doit etre refuse. Ajouter ensuite un trajet valide.
5. Depuis `Port-Lumiere` (ID 1) vers `Lac-Bleu` (ID 4), le plus court chemin
   de demonstration est `Port-Lumiere -> Val-des-Pins -> Mont-Rouge -> Lac-Bleu`,
   soit 10.0 km.
6. Explorer de l'ID 1 a l'ID 4 et verifier que chaque chemin ne repete aucun
   lieu. Pour tester un reseau sans chemin, ajouter des lieux sans trajet entre eux.
7. Supprimer un lieu qui a des trajets et verifier que ces trajets disparaissent.
8. Sauvegarder, quitter, relancer et verifier que lieux et trajets (y compris les
   noms avec espaces) ont ete conserves.
9. Pour tester les erreurs de fichier, modifier une ligne de `gps_data.txt`
   (par exemple un trajet vers un ID absent) : l'erreur et son numero de ligne
   doivent etre signales et le programme ne doit pas ecraser automatiquement le fichier.
