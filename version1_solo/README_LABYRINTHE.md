# Jeu de Labyrinthe en C

## Description

Jeu de labyrinthe en mode terminal où le joueur doit naviguer à travers un labyrinthe pour atteindre la sortie tout en collectant des trésors et en évitant des pièges.

## Éléments du jeu

- `@` : Joueur
- `#` : Mur
- `S` : Sortie (objectif)
- `T` : Trésor (+10 points)
- `X` : Piège (-5 points)
- ` ` : Case vide

## Compilation

```bash
gcc -o labyrinthe LABYRINTHE.c
```

## Exécution

```bash
./labyrinthe
```

Puis entrez le nom du fichier de labyrinthe (par exemple : `labyrinthe1.laby`)

## Commandes

- `Z` : Déplacer vers le haut
- `Q` : Déplacer vers la gauche
- `S` : Déplacer vers le bas
- `D` : Déplacer vers la droite
- `+` : Zoomer
- `-` : Dézoomer
- `U` : Annuler le dernier déplacement
- `R` : Recommencer le niveau
- `X` : Quitter le jeu

## Fichiers de labyrinthe fournis

- `labyrinthe1.laby` : Niveau simple avec 2 trésors et 1 piège
- `labyrinthe2.laby` : Niveau plus complexe avec 2 trésors

## Créer votre propre labyrinthe

Créez un fichier texte avec :
- Exactement 12 lignes de 12 caractères
- Des bordures en `#`
- Un joueur `@` (position de départ)
- Une sortie `S`
- Optionnellement des trésors `T` et pièges `X`

## Objectif

Atteignez la sortie (`S`) en collectant le maximum de trésors tout en évitant les pièges pour obtenir le meilleur score !
