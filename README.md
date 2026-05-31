# Sokoban en C (SAÉ 1.01 · 1.02)

## 📋 Description

Implémentation d'un jeu Sokoban jouable en console. Le projet inclut un moteur de jeu permettant le déplacement du joueur sur une grille, la poussée de caisses et la détection de fin de niveau. Une version automatisée permet aussi de rejouer une partie depuis un fichier de déplacements pré-enregistrés.

## 🛠️ Technos

- **C** – Langage de programmation principal
- **Algorithmique** – Gestion d'états de jeu, parcours de grille
- **Manipulation de fichiers** – Chargement de niveaux, sauvegarde de répliques

## 📚 Compétences travaillées

- **C1 – Réaliser un développement d'application**
  - Conception et implémentation d'une application console structurée
  - Gestion de la mécanique de jeu et des états
  - Débogage et tests

## 🚀 Installation / Utilisation

### Prérequis
- Compilateur C (gcc, clang)
- Make (optionnel)

### Compilation
```bash
gcc -o sokoban main.c -Wall -Wextra
# ou avec Make si disponible
make
```

### Lancement
```bash
./sokoban [fichier_niveau]
```

### Contrôles
- **Z** – Déplacer vers le haut
- **S** – Déplacer vers le bas
- **Q** – Déplacer vers la gauche
- **D** – Déplacer vers la droite
- **R** – Rejouer depuis un fichier de déplacements
- **Q** – Quitter

## 👤 Auteur

**Evan Cariou** – Année 1 BUT Informatique (2025-2026)
