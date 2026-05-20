# Nonogramme

Implémentation en langage C d'un logiciel de gestion de grilles de
nonogrammes (picross / paint-by-numbers). Le programme permet de charger
une grille depuis un fichier texte, de l'afficher dans la console, de la
remplir progressivement, de sauvegarder/recharger une progression et —
en bonus — de la résoudre automatiquement.

## Compilation

```sh
cmake -S . -B build
cmake --build build
./build/nonogramme jad.nono
```

CLion ouvre le projet directement via `CMakeLists.txt`.

## Utilisation

Au lancement, le programme affiche une bannière, la légende et le menu.
Les commandes disponibles :

| Commande     | Effet                                       |
|--------------|---------------------------------------------|
| `o [chemin]` | Ouvrir un fichier `.nono`                   |
| `t <x> <y>`  | Toggle la case (x = colonne, y = ligne)     |
| `d`          | Réafficher la grille                        |
| `c`          | Vérifier si la grille est résolue           |
| `r`          | Réinitialiser la grille                     |
| `s [chemin]` | Sauvegarder la progression                  |
| `l [chemin]` | Recharger une progression                   |
| `a`          | Solveur automatique (bonus)                 |
| `h`          | Aide                                        |
| `q`          | Quitter                                     |

Légende d'affichage : `#` = case noire, `.` = case blanche.

## Format de fichier `.nono`

```
<rows> <cols>
ROWS
<contraintes ligne 1, séparées par ;>
...
COLS
<contraintes colonne 1, séparées par ;>
...
GRID
<grille : 0 = case blanche, 1 = case noire>
```

Une ligne contenant uniquement `0` signifie aucun groupe. Les lignes
vides et celles commençant par `#` sont ignorées par le parser.

Exemple : voir `jad.nono`.

## Architecture

Le projet est organisé en trois couches strictement séparées :

```
main.c
  └── consoleIo.{c,h}      Interaction utilisateur (lecture + affichage)
        └── services.{c,h} Logique métier (load/save, toggle, solve)
              └── nonogram.{c,h} + structure  Entités et contraintes
```

### Couche structure (entités)

| Fichier                          | Contenu                                                      |
|----------------------------------|--------------------------------------------------------------|
| `pixel.h`                        | enum `Pixel { BLACK, WHITE }`                                |
| `constraint.h`                   | struct value-type `Constraint`                               |
| `constraint_cell.h`              | forward declaration de `ConstraintCell`                      |
| `constraint_cell_internal.h`     | layout + API privée de `ConstraintCell`                      |
| `constraint_cell.c`              | implémentation                                               |
| `constraints.{h,_internal.h,c}`  | linked list de `ConstraintCell`                              |
| `dimension.{h,_internal.h,c}`    | largeur + hauteur                                            |
| `grid.{h,_internal.h,c}`         | matrice `Pixel**`                                            |
| `nonogram.{h,c}`                 | composition (Dimension + Constraints rows/cols + Grid)       |

Les en-têtes `*_internal.h` exposent le layout des structures et les
fonctions privées uniquement aux modules « amis » (équivalent C de la
visibilité `package-private`). Le code applicatif n'inclut jamais que
`nonogram.h` et `pixel.h`.

### Couche services (logique métier)

`services.c` détient le `Nonogram*` courant et expose des opérations de
haut niveau : ouverture, sauvegarde, rechargement, toggle, reset, solveur,
vérification. Aucun appel à la couche structure depuis le reste du code
ne passe en dehors de services.

### Couche console (présentation)

La couche console ne contient aucune logique métier. Elle lit les
commandes sur `stdin`, appelle les fonctions `services...()` et affiche
la grille et les messages renvoyés. Elle est répartie en cinq fichiers
de responsabilités distinctes :

| Fichier              | Rôle                                                       |
|----------------------|------------------------------------------------------------|
| `consoleIo.{h,c}`    | Point d'entrée public et boucle/dispatcher                 |
| `consoleDisplay.{h,c}` | Bannière, menu, légende, messages info/erreur            |
| `consoleInput.{h,c}` | Lecture de ligne, prompts (coordonnées, chemin, oui/non)   |
| `consoleCommands.{h,c}` | Handlers (`handleOpen`, `handleToggle`, ...)            |
| `consoleGridView.{h,c}` | Rendu de la grille avec contraintes en marge            |

## Solveur automatique (bonus)

Le solveur combine deux techniques :

1. **Propagation ligne par ligne** : pour chaque ligne et chaque colonne,
   on énumère tous les placements valides des contraintes compatibles
   avec l'état courant, puis on intersecte. Toute case noire dans *tous*
   les placements valides peut être marquée noire ; toute case blanche
   dans *tous* les placements peut être marquée blanche.
2. **Backtracking** : si la propagation seule ne suffit pas, on choisit
   la première case indéterminée, on essaie d'abord noire puis blanche,
   on relance la propagation et on remonte en cas de contradiction.

Cette combinaison résout toutes les grilles valides, y compris celles
admettant plusieurs solutions.

## Conventions de code

Voir [NAMING_RULES.md](NAMING_RULES.md). En résumé :

- **Fonctions, variables, structs** : `camelCase`, commençant par un
  verbe pour les fonctions.
- **Constantes** : `SNAKE_CASE`.
- **Noms** : tous en anglais, descriptifs, sans préfixe ni suffixe de
  type.

## Modèle d'entités

Voir [doc/nonogram_entity.puml](doc/nonogram_entity.puml) pour le diagramme
PlantUML de référence.
