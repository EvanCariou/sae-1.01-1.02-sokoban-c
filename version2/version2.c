/*
 * Jeu du Sokoban en mode autonome
 * Auteur : Cariou Evan et Eloi Cossec
 * Version 2
 * Date : 09/11/2025
 */

// Fichiers inclus
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

// Constantes de taille
#define NB_LIGNES 12
#define NB_COLONNES 12
#define TAILLE_MAX_DEPLACEMENTS 1000

// Types
typedef char t_plateau[NB_LIGNES][NB_COLONNES];
typedef char t_tab_deplacement[TAILLE_MAX_DEPLACEMENTS];

// Structure pour mémoriser une position
typedef struct {
    int ligne;
    int colonne;
} t_position;

typedef t_position t_tab_positions[TAILLE_MAX_DEPLACEMENTS];

// Constantes pour les éléments du plateau
const char MUR = '#';
const char CAISSE = '$';
const char CIBLE = '.';
const char SOKOBAN = '@';
const char CAISSE_SUR_CIBLE = '*';
const char SOKOBAN_SUR_CIBLE = '+';
const char CASE_VIDE = ' ';

// Constantes pour les commandes
const char AVANCER = 'h';
const char GAUCHE = 'g';
const char DROITE = 'd';
const char RECULER = 'b';
const char ARRETER = 'x';

// Constantes pour les codes de déplacements
const char DEP_GAUCHE = 'g';
const char DEP_HAUT = 'h';
const char DEP_BAS = 'b';
const char DEP_DROITE = 'd';
const char DEP_GAUCHE_CAISSE = 'G';
const char DEP_HAUT_CAISSE = 'H';
const char DEP_BAS_CAISSE = 'B';
const char DEP_DROITE_CAISSE = 'D';

// Constantes pour le zoom
const int ZOOM_MIN = 1;
const int ZOOM_MAX = 3;

// Déclaration des procédures et fonctions
void charger_partie(t_plateau plateau, char fichier[]);

void enregistrer_partie(t_plateau plateau, char fichier[]);

void charger_deplacements(t_tab_deplacement t, char fichier[], int *nb);

void afficher_entete(char fichier[], int nbDeplacements);

void afficher_plateau_zoom(t_plateau plateau, int zoom);

bool gagne(t_plateau plateau);

bool cible(t_plateau plateau, int ligne, int colonne);

void trouver_sokoban(t_plateau plateau, int *ligne, int *colonne);

void deplacer(t_plateau plateau, char direction, int *nbDeplacements,
              t_tab_deplacement tabDepl, int *nbDeplTotal);

void jouer_autonome(t_plateau plateau, t_tab_deplacement deplacements,
                    int nbDeplacements, char fichierSok[],
                    char fichierDep[]);
                    
void annuler_deplacement(t_plateau plateau, t_tab_deplacement tabDepl,
                         int *nbDeplTotal, int *nbDeplacements);

void enregistrer_deplacements(t_tab_deplacement t, int nb, char fic[]);

int optimiser_deplacements(t_tab_deplacement depInitiaux, int nbDepInitiaux, t_tab_deplacement depEffectue, int nbDepEffectue,
                           t_tab_positions positions,
                           t_tab_deplacement depOptimises);

int supp_dep_non_joues(t_tab_deplacement depInitiaux, int nbDepInitiaux, t_tab_deplacement depEffectue, int nbDepEffectue,
                       t_tab_deplacement depFinaux);

// Programme principal du jeu
int main(){
    t_plateau plateau;
    t_tab_deplacement deplacements;
    char fichierSok[50];
    char fichierDep[1000];
    int nbDeplacements = 0;

    printf("Nom du fichier de partie (.sok) : ");
    scanf("%s", fichierSok);

    printf("Nom du fichier de deplacements (.dep) : ");
    scanf("%s", fichierDep);

    charger_partie(plateau, fichierSok);
    charger_deplacements(deplacements, fichierDep, &nbDeplacements);
    jouer_autonome(plateau, deplacements, nbDeplacements,
                   fichierSok, fichierDep);

    return EXIT_SUCCESS;
}

// Charge une partie depuis un fichier
void charger_partie(t_plateau plateau, char fichier[]){
    FILE *f;
    char finDeLigne;

    f = fopen(fichier, "r");
    if (f == NULL){
        printf("ERREUR SUR FICHIER");
        exit(EXIT_FAILURE);
    } else {
        for (int ligne = 0; ligne < NB_LIGNES; ligne++){
            for (int colonne = 0; colonne < NB_COLONNES; colonne++){
                fread(&plateau[ligne][colonne], sizeof(char), 1, f);
            }
            fread(&finDeLigne, sizeof(char), 1, f);
        }
        fclose(f);
    }
}

// Charge les déplacements depuis un fichier
void charger_deplacements(t_tab_deplacement t, char fichier[], int *nb){
    FILE *f;
    char dep;
    *nb = 0;

    f = fopen(fichier, "r");
    if (f == NULL){
        printf("FICHIER NON TROUVE\n");
    } else {
        fread(&dep, sizeof(char), 1, f);
        if (feof(f)){
            printf("FICHIER VIDE\n");
        } else {
            while (!feof(f)){
                t[*nb] = dep;
                (*nb)++;
                fread(&dep, sizeof(char), 1, f);
            }
        }
    }
    fclose(f);
}

// Enregistre une partie dans un fichier
void enregistrer_partie(t_plateau plateau, char fichier[]){
    FILE *f;
    char finDeLigne = '\n';

    f = fopen(fichier, "w");
    for (int ligne = 0; ligne < NB_LIGNES; ligne++){
        for (int colonne = 0; colonne < NB_COLONNES; colonne++){
            fwrite(&plateau[ligne][colonne], sizeof(char), 1, f);
        }
        fwrite(&finDeLigne, sizeof(char), 1, f);
    }
    fclose(f);
}

// Affiche l'entête du jeu
void afficher_entete(char fichier[], int nbDeplacement){
    system("clear");
    printf("==============================================\n");
    printf("           SOKOBAN - %s\n", fichier);
    printf("==============================================\n");
    printf("Commandes : H=haut, G=gauche, B=bas, D=droite\n");
    printf("==============================================\n");
    printf("Nombre de deplacements : %d\n", nbDeplacement);
    printf("==============================================\n");
}

// Affiche le plateau avec un facteur de zoom
void afficher_plateau_zoom(t_plateau plateau, int zoom){
    for (int ligne = 0; ligne < NB_LIGNES; ligne++){
        for (int repLigne = 0; repLigne < zoom; repLigne++){
            for (int colonne = 0; colonne < NB_COLONNES; colonne++){
                for (int repCol = 0; repCol < zoom; repCol++){
                    printf("%c", plateau[ligne][colonne]);
                }
            }
            printf("\n");
        }
    }
}

// Vérifie si la partie est gagnée
bool gagne(t_plateau plateau){
    for (int i = 0; i < NB_LIGNES; i++){
        for (int j = 0; j < NB_COLONNES; j++){
            if ((plateau[i][j] == CIBLE)
                || (plateau[i][j] == SOKOBAN_SUR_CIBLE)){
                return false;
            }
        }
    }
    return true;
}

// Vérifie si une case est une cible
bool cible(t_plateau plateau, int ligne, int colonne){
    bool resultat = false;
    if ((plateau[ligne][colonne] == CIBLE)
        || (plateau[ligne][colonne] == CAISSE_SUR_CIBLE)
        || (plateau[ligne][colonne] == SOKOBAN_SUR_CIBLE)){
        resultat = true;
    }
    return resultat;
}

// Trouve la position du Sokoban sur le plateau
void trouver_sokoban(t_plateau plateau, int *ligne, int *colonne){
    for (int i = 0; i < NB_LIGNES; i++){
        for (int j = 0; j < NB_COLONNES; j++){
            if ((plateau[i][j] == SOKOBAN)
                || (plateau[i][j] == SOKOBAN_SUR_CIBLE)){
                *ligne = i;
                *colonne = j;
                return;
            }
        }
    }
}

// Libère la case où se trouve Sokoban
void liberer_case_sokoban(t_plateau plateau, int ligne, int colonne){
    if (plateau[ligne][colonne] == SOKOBAN_SUR_CIBLE){
        plateau[ligne][colonne] = CIBLE;
    }
    else{
        plateau[ligne][colonne] = CASE_VIDE;
    }
}

// Déplace une caisse d'une position à une autre
void deplacer_caisse(t_plateau plateau, int ligneActuelle,
                     int colonneActuelle, int ligneDestination,
                     int colonneDestination){
    if (plateau[ligneActuelle][colonneActuelle] == CAISSE_SUR_CIBLE){
        plateau[ligneActuelle][colonneActuelle] = CIBLE;
    }
    else{
        plateau[ligneActuelle][colonneActuelle] = CASE_VIDE;
    }
    if (plateau[ligneDestination][colonneDestination] == CIBLE){
        plateau[ligneDestination][colonneDestination] = CAISSE_SUR_CIBLE;
    }
    else{
        plateau[ligneDestination][colonneDestination] = CAISSE;
    }
}

// Place Sokoban sur une case
void placer_sokoban(t_plateau plateau, int ligne, int colonne,
                    char ancienneCase){
    if ((ancienneCase == CIBLE) || (ancienneCase == CAISSE_SUR_CIBLE)){
        plateau[ligne][colonne] = SOKOBAN_SUR_CIBLE;
    }
    else{
        plateau[ligne][colonne] = SOKOBAN;
    }
}

// Déplace le Sokoban dans une direction donnée
void deplacer(t_plateau plateau, char direction, int *nbDeplacements,
              t_tab_deplacement tabDepl, int *nbDeplTotal){
    int ligneSokoban;
    int colonneSokoban;
    int nouvelleLigne;
    int nouvelleColonne;

    trouver_sokoban(plateau, &ligneSokoban, &colonneSokoban);
    nouvelleLigne = ligneSokoban;
    nouvelleColonne = colonneSokoban;

    if (direction == AVANCER){
        nouvelleLigne--;
    }
    else if (direction == RECULER){
        nouvelleLigne++;
    }
    else if (direction == GAUCHE){
        nouvelleColonne--;
    }
    else if (direction == DROITE){
        nouvelleColonne++;
    }
    else{
        return;
    }

    char caseDestination = plateau[nouvelleLigne][nouvelleColonne];

    if (caseDestination == MUR){
        return;
    }

    if ((caseDestination == CASE_VIDE) || (caseDestination == CIBLE)){
        liberer_case_sokoban(plateau, ligneSokoban, colonneSokoban);
        placer_sokoban(plateau, nouvelleLigne, nouvelleColonne,
                       caseDestination);

        if (direction == AVANCER){
            tabDepl[*nbDeplTotal] = DEP_HAUT;
            (*nbDeplTotal)++;
        }
        else if (direction == RECULER){
            tabDepl[*nbDeplTotal] = DEP_BAS;
            (*nbDeplTotal)++;
        }
        else if (direction == GAUCHE){
            tabDepl[*nbDeplTotal] = DEP_GAUCHE;
            (*nbDeplTotal)++;
        }
        else if (direction == DROITE){
            tabDepl[*nbDeplTotal] = DEP_DROITE;
            (*nbDeplTotal)++;
        }
        (*nbDeplacements)++;
    }
    else if ((caseDestination == CAISSE) || (caseDestination == CAISSE_SUR_CIBLE)){
        int ligneDerriere = nouvelleLigne + (nouvelleLigne - ligneSokoban);
        int colonneDerriere = nouvelleColonne
                              + (nouvelleColonne - colonneSokoban);
        char caseDerriere = plateau[ligneDerriere][colonneDerriere];

        if ((caseDerriere == CASE_VIDE) || (caseDerriere == CIBLE)){
            liberer_case_sokoban(plateau, ligneSokoban, colonneSokoban);
            deplacer_caisse(plateau, nouvelleLigne, nouvelleColonne,
                            ligneDerriere, colonneDerriere);
            placer_sokoban(plateau, nouvelleLigne, nouvelleColonne,
                           caseDestination);

            if (direction == AVANCER){
                tabDepl[*nbDeplTotal] = DEP_HAUT_CAISSE;
                (*nbDeplTotal)++;
            }
            else if (direction == RECULER){
                tabDepl[*nbDeplTotal] = DEP_BAS_CAISSE;
                (*nbDeplTotal)++;
            }
            else if (direction == GAUCHE){
                tabDepl[*nbDeplTotal] = DEP_GAUCHE_CAISSE;
                (*nbDeplTotal)++;
            }
            else if (direction == DROITE){
                tabDepl[*nbDeplTotal] = DEP_DROITE_CAISSE;
                (*nbDeplTotal)++;
            }
            (*nbDeplacements)++;
        }
    }
}

// Joue une partie en mode autonome avec optimisation
void jouer_autonome(t_plateau plateau, t_tab_deplacement deplacements,
                    int nbDeplacements, char fichierSok[],
                    char fichierDep[]){
    int nbDeplEffectues = 0;
    int nbDeplTotal = 0;
    int ligneSokoban;
    int colonneSokoban;
    t_tab_deplacement tabDeplEffectue;
    t_tab_positions positions;
    t_tab_deplacement depSansNonJoues;
    t_tab_deplacement depOptimises;
    int nbDepSansNonJoues;
    int nbDepOptimises;
    char reponse;
    char nomFichier[100];

    afficher_entete(fichierSok, 0);
    afficher_plateau_zoom(plateau, 1);

    for (int i = 0; i < nbDeplacements; i++){
        char deplacement = deplacements[i];
        char direction;

        trouver_sokoban(plateau, &ligneSokoban, &colonneSokoban);
        positions[nbDeplTotal].ligne = ligneSokoban;
        positions[nbDeplTotal].colonne = colonneSokoban;

        if ((deplacement == DEP_HAUT) || (deplacement == DEP_HAUT_CAISSE)){
            direction = AVANCER;
        }
        else if ((deplacement == 'b') || (deplacement == 'B')){
            direction = RECULER;
        }
        else if ((deplacement == 'g') || (deplacement == 'G')){
            direction = GAUCHE;
        }
        else if ((deplacement == 'd') || (deplacement == 'D')){
            direction = DROITE;
        }
        else{
            continue;
        }

        deplacer(plateau, direction, &nbDeplEffectues,
                 tabDeplEffectue, &nbDeplTotal);

        afficher_entete(fichierSok, nbDeplEffectues);
        afficher_plateau_zoom(plateau, 1);

        usleep(250000);
    }

    printf("\n============================================\n");
    if (gagne(plateau)){
        printf("La suite de deplacements %s\n", fichierDep);
        printf("est bien une solution pour la partie %s.\n",
               fichierSok);
        printf("Elle contient %d caracteres.\n",
               nbDeplacements);

        nbDepSansNonJoues = supp_dep_non_joues(deplacements, nbDeplacements,tabDeplEffectue,nbDeplTotal,depSansNonJoues);
        nbDepOptimises = optimiser_deplacements(deplacements,nbDeplacements, depSansNonJoues, nbDepSansNonJoues, positions, depOptimises);

        printf("Apres optimisation elle contient %d caracteres.\n",
               nbDepOptimises);

        printf("Souhaitez-vous l'enregistrer (O/N) ? ");
        scanf(" %c", &reponse);

        if ((reponse == 'O') || (reponse == 'o')){
            printf("Nom du fichier d'enregistrement : ");
            scanf("%s", nomFichier);
            enregistrer_deplacements(depOptimises, nbDepOptimises,
                                     nomFichier);
            printf("Suite optimisee enregistree dans %s\n",
                   nomFichier);
        }
    }
    else{
        printf("La suite de deplacements %s\n", fichierDep);
        printf("N'EST PAS une solution pour la partie %s.\n",
               fichierSok);
    }
    printf("============================================\n");
}

// Annule le dernier déplacement effectué
void annuler_deplacement(t_plateau plateau, t_tab_deplacement tabDepl,
                         int *nbDeplTotal, int *nbDeplacements){
    if (*nbDeplTotal == 0){
        return;
    }
    int ligneSokoban;
    int colonneSokoban;
    int deltaLigne = 0;
    int deltaColonne = 0;
    bool avecCaisse = false;
    char dernierDeplacement = tabDepl[(*nbDeplTotal) - 1];

    if ((dernierDeplacement == DEP_GAUCHE) || (dernierDeplacement == DEP_GAUCHE_CAISSE)){
        deltaColonne = 1;
        avecCaisse = (dernierDeplacement == DEP_GAUCHE_CAISSE);
    }
    else if ((dernierDeplacement == DEP_DROITE) || (dernierDeplacement == DEP_DROITE_CAISSE)){
        deltaColonne = -1;
        avecCaisse = (dernierDeplacement == DEP_DROITE_CAISSE);
    }
    else if ((dernierDeplacement == DEP_HAUT) || (dernierDeplacement == DEP_HAUT_CAISSE)){
        deltaLigne = 1;
        avecCaisse = (dernierDeplacement == DEP_HAUT_CAISSE);
    }
    else if ((dernierDeplacement == DEP_BAS) || (dernierDeplacement == DEP_BAS_CAISSE)){
        deltaLigne = -1;
        avecCaisse = (dernierDeplacement == DEP_BAS_CAISSE);
    }
 
    trouver_sokoban(plateau, &ligneSokoban, &colonneSokoban);
    int nouvelleL = ligneSokoban + deltaLigne;
    int nouvelleC = colonneSokoban + deltaColonne;

    if (!avecCaisse){
        if (plateau[ligneSokoban][colonneSokoban] == SOKOBAN_SUR_CIBLE){
            plateau[ligneSokoban][colonneSokoban] = CIBLE;
        }
        else{
            plateau[ligneSokoban][colonneSokoban] = CASE_VIDE;
        }
        if (cible(plateau, nouvelleL, nouvelleC)){
            plateau[nouvelleL][nouvelleC] = SOKOBAN_SUR_CIBLE;
        }
        else{
            plateau[nouvelleL][nouvelleC] = SOKOBAN;
        }
    }
    else{
        int ligneCaisse = ligneSokoban - deltaLigne;
        int colonneCaisse = colonneSokoban - deltaColonne;

        if (plateau[ligneCaisse][colonneCaisse] == CAISSE_SUR_CIBLE){
            plateau[ligneCaisse][colonneCaisse] = CIBLE;
        }
        else{
            plateau[ligneCaisse][colonneCaisse] = CASE_VIDE;
        }

        if (plateau[ligneSokoban][colonneSokoban] == SOKOBAN_SUR_CIBLE){
            plateau[ligneSokoban][colonneSokoban] = CAISSE_SUR_CIBLE;
        }
        else{
            plateau[ligneSokoban][colonneSokoban] = CAISSE;
        }

        if (cible(plateau, nouvelleL, nouvelleC)){
            plateau[nouvelleL][nouvelleC] = SOKOBAN_SUR_CIBLE;
        }
        else{
            plateau[nouvelleL][nouvelleC] = SOKOBAN;
        }
    }
    (*nbDeplTotal)--;
    (*nbDeplacements)--;
}

// Supprime les déplacements non joués
int supp_dep_non_joues(t_tab_deplacement depInitiaux, int nbDepInitiaux,
                       t_tab_deplacement depEffectue, int nbDepEffectue,
                       t_tab_deplacement depFinaux){
    int i;

    for (i = 0; i < nbDepEffectue; i++){
        depFinaux[i] = depEffectue[i];
    }

    return nbDepEffectue;
}

// Supprime les séquences inutiles dans les déplacements
int optimiser_deplacements(t_tab_deplacement depInitiaux, int nbDepInitiaux, t_tab_deplacement depEffectue,
    int nbDepEffectue, t_tab_positions positions, t_tab_deplacement depOptimises){
    int i;
    int j;
    int nbOptimises;
    bool estSequenceInutile;
    bool dejaMarque[TAILLE_MAX_DEPLACEMENTS];

    for (i = 0; i < nbDepEffectue; i++){
        dejaMarque[i] = false;
    }
    for (i = 0; i < nbDepEffectue; i++){
        if (!dejaMarque[i]){
            estSequenceInutile = false;

            for (j = i + 1; j < nbDepEffectue; j++){
                if ((positions[i].ligne == positions[j].ligne) && (positions[i].colonne == positions[j].colonne)){
                    estSequenceInutile = true;
                    if ((depEffectue[i] == DEP_GAUCHE)|| (depEffectue[i] == DEP_DROITE)
                        || (depEffectue[i] == DEP_HAUT) || (depEffectue[i] == DEP_BAS)){
                        
                            if ((depEffectue[j] == DEP_GAUCHE) || (depEffectue[j] == DEP_DROITE)
                                || (depEffectue[j] == DEP_HAUT) || (depEffectue[j] == DEP_BAS)){

                            for (int k = i; k < j; k++){
                                dejaMarque[k] = true;
                            }
                        } else{
                            estSequenceInutile = false;
                        }
                    } else{
                        estSequenceInutile = false;
                    }
                    if (estSequenceInutile){
                        break;
                    }
                }
            }
        }
    }

    nbOptimises = 0;
    for (i = 0; i < nbDepEffectue; i++){
        if (!dejaMarque[i]){
            depOptimises[nbOptimises] = depEffectue[i];
            nbOptimises++;
        }
    }

    return nbOptimises;
}

// Enregistre les déplacements dans un fichier
void enregistrer_deplacements(t_tab_deplacement t, int nb, char fic[]){
    FILE *f;
    f = fopen(fic, "w");
    if (f == NULL){
        printf("ERREUR: impossible de creer le fichier %s\n", fic);
        return;
    }

    for (int i = 0; i < nb; i++){
        fwrite(&t[i], sizeof(char), 1, f);
    }

    fclose(f);
}
