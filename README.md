# Nonogramme

Implémentation en langage C d'un logiciel de gestion de grilles de **nonogrammes**
(picross / paint-by-numbers). Le programme permet de charger une grille depuis
un fichier texte, de l'afficher dans la console, de la remplir progressivement,
de sauvegarder/recharger une progression et — en bonus — de la résoudre
automatiquement.

## Sommaire

- [Compilation](#compilation)
- [Utilisation](#utilisation)
- [Format de fichier `.nono`](#format-de-fichier-nono)
- [Architecture](#architecture)
- [Conventions de code](#conventions-de-code)
- [Workflow Git (GitFlow)](#workflow-git-gitflow)
- [Tests](#tests)

## Compilation

```sh
make            # construit bin/nonogram
make test       # construit et exécute les tests unitaires
make clean
```

Prérequis : un compilateur C11 (gcc ou clang) et GNU make.

## Utilisation

```sh
./bin/nonogram examples/jad.nono            # mode interactif
./bin/nonogram --solve examples/jad.nono    # résolution automatique (bonus)
./bin/nonogram --version
```

### Commandes interactives

| Commande            | Effet                                          |
|---------------------|------------------------------------------------|
| `f <lig> <col>`     | Remplit la case (case noire)                   |
| `x <lig> <col>`     | Marque la case comme vide (croix)              |
| `e <lig> <col>`     | Efface la case                                 |
| `d`                 | Réaffiche la grille                            |
| `c`                 | Vérifie si la grille est résolue               |
| `r`                 | Réinitialise la grille (confirmation requise)  |
| `s`                 | Sauvegarde la progression dans un fichier      |
| `l`                 | Recharge une progression                       |
| `a`                 | Lance le solveur automatique (bonus)           |
| `h`                 | Affiche l'aide                                 |
| `q`                 | Quitte le programme                            |

Les coordonnées sont en base 1 : `f 3 7` remplit la case ligne 3, colonne 7.

### Légende d'affichage

```
.  case vide / non décidée
#  case remplie (noire)
x  case marquée comme vide (croix)
```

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
<grille solution, 0 = case vide, 1 = case noire>
```

Une ligne contenant uniquement `0` signifie aucun groupe.
Les lignes vides et les lignes commençant par `#` sont ignorées.

### Exemple (`examples/jad.nono`)

```
4 11
ROWS
1;1;2
1;1;1;1;1
1;1;3;1;1
2;1;1;2
COLS
1
1
4
0
3
1;1
3
0
4
1;1
2
GRID
00100100110
00101010101
10101110101
01101010110
```

### Format de sauvegarde

Les fichiers de sauvegarde reprennent le format `.nono` et ajoutent une
section `PROGRESS` qui contient l'état du joueur (`0` vide, `1` rempli,
`2` croix). Ils sont entièrement auto-portants : ils peuvent être
rechargés directement comme une grille.

## Architecture

Le projet sépare clairement les responsabilités :

```
include/                en-têtes publics
  nonogram.h            types et constantes communs
  grid.h                manipulation de la structure grille
  file_io.h             chargement / sauvegarde
  display.h             affichage console
  input.h               interaction utilisateur
  solver.h              solveur automatique (bonus)
  utils.h               utilitaires (logs, chaînes)

src/                    implémentations
  grid.c                structures de données et contraintes
  file_io.c             gestion des fichiers .nono / .save
  display.c             rendu console
  input.c               lecture et parsing des commandes
  solver.c              propagation de contraintes + backtracking
  utils.c               utilitaires
  main.c                point d'entrée et boucle de jeu

tests/                  tests unitaires
examples/               grilles d'exemple
saves/                  destination par défaut des sauvegardes
```

### Modules

| Module            | Rôle                                                                |
|-------------------|---------------------------------------------------------------------|
| **grid**          | structures `nonogram_t` / `constraint_t`, validation de lignes      |
| **file_io**       | parsing du format `.nono`, chargement et écriture des sauvegardes   |
| **display**       | rendu console : grille, contraintes, légende, menu                  |
| **input**         | lecture stdin, parsing des commandes, saisie de coordonnées         |
| **solver**        | propagation ligne par ligne + retour sur trace (backtracking)       |
| **utils**         | logs, allocation sûre, trim                                         |

## Conventions de code

- **Standard** : C11.
- **Indentation** : 4 espaces, pas de tabulations.
- **Nommage** :
  - Fonctions et variables : `snake_case`.
  - Types : suffixe `_t` (`nonogram_t`, `cell_state_t`, ...).
  - Constantes et macros : `UPPER_SNAKE_CASE`.
  - Fonctions préfixées par leur module (`grid_*`, `file_*`, `display_*`...).
- **En-têtes** : un seul gardien `#ifndef MODULE_H / #define / #endif`.
- **Compilation** : code valide avec `-Wall -Wextra -Wpedantic -Wshadow
  -Wstrict-prototypes -Wmissing-prototypes` sans avertissement.
- **Mémoire** : chaque allocation possède un `free` symétrique ; aucune
  fuite (`grid_destroy` libère tout ce que `grid_create` alloue).

## Workflow Git (GitFlow)

Le dépôt suit GitFlow :

- `main` : versions stables uniquement.
- `develop` : intégration continue des fonctionnalités terminées.
- `feature/<nom>` : développement d'une nouvelle fonctionnalité,
  partant de `develop` et fusionnée dans `develop` via PR.
- `release/<version>` : préparation d'une livraison.
- `hotfix/<nom>` : correctifs urgents sur `main`.

Règles :

- Un commit, un changement cohérent ; messages descriptifs en anglais
  (`feat:`, `fix:`, `docs:`, `refactor:`, `test:` ...).
- Chaque PR doit être relue par un autre membre de l'équipe.
- Aucune fusion directe dans `develop` ou `main` (utiliser les PR).

## Tests

`make test` compile et exécute la suite de tests située dans
`tests/test_basic.c`. Elle couvre :

- création / destruction d'une grille,
- manipulation des contraintes (`constraint_total`, `constraint_min_length`,
  `constraint_validate_line`),
- chargement d'un fichier `.nono`,
- sauvegarde puis rechargement d'une progression,
- résolution automatique de plusieurs grilles (`jad`, `letter_t`, `plus`).

```
$ make test
...
34/34 tests passed
```

## Bonus : solveur automatique

Le solveur combine deux techniques :

1. **Propagation ligne par ligne.** Pour chaque ligne / colonne, on
   énumère tous les placements valides des groupes compatibles avec
   l'état courant, puis on intersecte : toute case remplie dans
   *tous* les placements valides peut être marquée remplie, toute
   case vide dans *tous* les placements peut être marquée vide.
2. **Backtracking.** Si la propagation seule ne suffit pas, on choisit
   la première case indéterminée, on essaie d'abord remplie puis vide,
   on relance la propagation et on remonte en cas de contradiction.

Cette combinaison résout toutes les grilles valides (y compris celles
admettant plusieurs solutions).
