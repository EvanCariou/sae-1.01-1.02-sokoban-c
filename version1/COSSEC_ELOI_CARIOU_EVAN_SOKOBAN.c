/*
 * Jeu du Sokoban en mode autonome
 * Auteur : Cariou Evan
 * Version 
 * Date : 09/11/2025
 */

/* Fichiers inclus */
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

/* Constantes de taille */
#define NB_LIGNES 12
#define NB_COLONNES 12
#define TAILLE_MAX_DEPLACEMENTS 1000

/* Types */
typedef char t_plateau[NB_LIGNES][NB_COLONNES];
typedef char t_tabDeplacement[TAILLE_MAX_DEPLACEMENTS];

/* Constantes pour les éléments du plateau */
const char MUR = '#';
const char CAISSE = '$';
const char CIBLE = '.';
const char SOKOBAN = '@';
const char CAISSE_SUR_CIBLE = '*';
const char SOKOBAN_SUR_CIBLE = '+';
const char VIDE = ' ';

/* Constantes pour les commandes */
const char AVANCER = 'h';
const char GAUCHE = 'g';
const char DROITE = 'd';
const char RECULER = 'b';
const char ARRETER = 'x';


/* Constantes pour les codes de déplacements */
const char DEP_GAUCHE = 'g';
const char DEP_HAUT = 'h';
const char DEP_BAS = 'b';
const char DEP_DROITE = 'd';
const char DEP_GAUCHE_CAISSE = 'G';
const char DEP_HAUT_CAISSE = 'H';
const char DEP_BAS_CAISSE = 'B';
const char DEP_DROITE_CAISSE = 'D';

/* Constantes pour le zoom */
const int ZOOM_MIN = 1;
const int ZOOM_MAX = 3;

/* Déclaration des procédures et fonctions */
void charger_partie(t_plateau plateau, char fichier[]);
void enregistrer_partie(t_plateau plateau, char fichier[]);
void chargerDeplacements(t_tabDeplacement t, char fichier[], int * nb);
void afficher_entete(char fichier[], int nbDeplacements);
void afficher_plateau_zoom(t_plateau plateau, int zoom);
bool gagne(t_plateau plateau);
bool cible(t_plateau plateau, int ligne, int colonne);
void trouver_sokoban(t_plateau plateau, int *ligne, int *colonne);
void deplacer(t_plateau plateau, char direction, int *nbDeplacements,
              t_tabDeplacement tabDepl, int *nbDeplTotal);
void jouerAutonome(t_plateau plateau, t_tabDeplacement deplacements,
                   int nbDeplacements, char fichierSok[], char fichierDep[]);
void annuler_deplacement(t_plateau plateau, t_tabDeplacement tabDepl,
                        int *nbDeplTotal, int *nbDeplacements);
void enregistrerDeplacements(t_tabDeplacement t, int nb, char fic[]);


/*
 * Programme principal du jeu 
 * Charge une partie depuis un fichier .sok et une suite de déplacements depuis un fichier .dep
 * Puis joue automatiquement la partie et affiche le bilan
 */
int main(){
   t_plateau plateau;
   t_tabDeplacement deplacements;
   char fichierSok[50];
   char fichierDep[1000];
   int nbDeplacements = 0;

   // Étape 1 : Demander le nom du fichier .sok
   printf("Nom du fichier de partie (.sok) : ");
   scanf("%s", fichierSok);

   // Étape 2 : Demander le nom du fichier .dep
   printf("Nom du fichier de deplacements (.dep) : ");
   scanf("%s", fichierDep);

   // Charger la partie
   charger_partie(plateau, fichierSok);

   // Charger les déplacements
   chargerDeplacements(deplacements, fichierDep, &nbDeplacements);

   // Étape 3 et 4 : Jouer automatiquement et afficher le bilan
   jouerAutonome(plateau, deplacements, nbDeplacements, fichierSok, fichierDep);

   return EXIT_SUCCESS;
}

/*
 * Charge une partie depuis un fichier
 * Lit les 12x12 caractères du fichier et remplit le plateau
 */
void charger_partie(t_plateau plateau, char fichier[]){
   FILE * f;
   char finDeLigne;

   f = fopen(fichier, "r");
   if (f==NULL){
       printf("ERREUR SUR FICHIER");
       exit(EXIT_FAILURE);
   } else {
       for (int ligne=0 ; ligne<NB_LIGNES ; ligne++){
           for (int colonne=0 ; colonne<NB_COLONNES ; colonne++){
               fread(&plateau[ligne][colonne], sizeof(char), 1, f);
           }
           fread(&finDeLigne, sizeof(char), 1, f);
       }
       fclose(f);
   }
}

/*
 * Charge les déplacements depuis un fichier
 * Lit les caractères du fichier et les stocke dans le tableau
 * Retourne le nombre de déplacements lus via le paramètre nb
 */
void chargerDeplacements(t_tabDeplacement t, char fichier[], int * nb){
    FILE * f;
    char dep;
    *nb = 0;

    f = fopen(fichier, "r");
    if (f==NULL){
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

/*
 * Enregistre une partie dans un fichier
 * Écrit les 12x12 caractères du plateau dans le fichier
 */
void enregistrer_partie(t_plateau plateau, char fichier[]){
   FILE * f;
   char finDeLigne='\n';

   f = fopen(fichier, "w");
   for (int ligne=0 ; ligne<NB_LIGNES ; ligne++){
       for (int colonne=0 ; colonne<NB_COLONNES ; colonne++){
           fwrite(&plateau[ligne][colonne], sizeof(char), 1, f);
       }
       fwrite(&finDeLigne, sizeof(char), 1, f);
   }
   fclose(f);
}

/*
 * Affiche l'entête du jeu avec les informations
 * Efface l'écran puis affiche le titre, les commandes et le compteur
 */
void afficher_entete(char fichier[], int nbDeplacement){
   system("clear");
   printf("====================================================\n");
   printf("                 SOKOBAN - %s\n", fichier);
   printf("====================================================\n");
   printf("Commandes : H=haut, G=gauche, B=bas, D=droite\n");
   printf("====================================================\n");
   printf("Nombre de deplacements : %d\n", nbDeplacement);
   printf("====================================================\n");
}

/*
 * Affiche le plateau avec un facteur de zoom
 * Affiche le plateau en multipliant chaque caractère selon le facteur de zoom
 */
void afficher_plateau_zoom(t_plateau plateau, int zoom){
    for(int ligne = 0; ligne < NB_LIGNES; ligne++){
        for(int repLigne = 0; repLigne < zoom; repLigne++){
            for(int colonne = 0; colonne < NB_COLONNES; colonne++){
                for(int repCol = 0; repCol < zoom; repCol++){
                    printf("%c", plateau[ligne][colonne]);
                }
            }
            printf("\n");
        }
    }
}

/*
 * Vérifie si la partie est gagnée
 * La partie est gagnée quand il n'y a plus de caisse hors cible
 * et qu'il n'y a plus de cible vide
 */
bool gagne(t_plateau plateau){
    for(int i=0; i<NB_LIGNES; i++){
        for(int j=0; j<NB_COLONNES; j++){
            if (plateau[i][j] == CIBLE || plateau[i][j]== SOKOBAN_SUR_CIBLE){
                return false;
            }
        }
    
    }
    return true;
}

/*
 * Vérifie si une case est une cible
 * Retourne true si la case contient une cible (vide, avec caisse ou avec Sokoban)
 */
bool cible(t_plateau plateau, int ligne, int colonne){
    bool resultat = false;
    if(plateau[ligne][colonne] == CIBLE || plateau[ligne][colonne] == CAISSE_SUR_CIBLE 
        || plateau[ligne][colonne] == SOKOBAN_SUR_CIBLE){
            resultat = true;
        }
        return resultat;
}

/*
 * Trouve la position du Sokoban sur le plateau
 * Parcourt le plateau pour localiser le personnage Sokoban
 * Retourne la position via les paramètres ligne et colonne
 */
void trouver_sokoban(t_plateau plateau, int *ligne, int *colonne){
    for(int i=0; i<NB_LIGNES; i++){
        for(int j=0; j<NB_COLONNES; j++){
            if(plateau[i][j] == SOKOBAN || plateau[i][j] == SOKOBAN_SUR_CIBLE){
                *ligne = i;
                *colonne = j;
                return;
            }
        }
    }
}

/*
 * Déplace le Sokoban dans une direction donnée
 * Gère le déplacement simple ou la poussée d'une caisse si possible
 * Mémorise le déplacement dans le tableau tabDepl
 */
void deplacer(t_plateau plateau, char direction, int *nbDeplacements,
              t_tabDeplacement tabDepl, int *nbDeplTotal){
   int ligneSokoban;
   int colonneSokoban;
   int nouvelleColonne;
   int nouvelleLigne;

   trouver_sokoban(plateau, &ligneSokoban, &colonneSokoban);
   nouvelleColonne = colonneSokoban;
   nouvelleLigne = ligneSokoban;

   // Calculer la nouvelle position selon la direction
   if (direction == AVANCER){
       nouvelleLigne--;
   }
   else if(direction == RECULER){
       nouvelleLigne++;
   }
   else if(direction == GAUCHE){
       nouvelleColonne--;
   }
   else if(direction == DROITE){
       nouvelleColonne++;
   }
   else{
       return;
   }

   char caseDestination = plateau[nouvelleLigne][nouvelleColonne];

   // Cas 1 : C'est un mur
   if (caseDestination == MUR){
       return;
   }

   // Cas 2 : Case vide ou cible
   if((caseDestination == VIDE) || (caseDestination == CIBLE)){
       if (plateau[ligneSokoban][colonneSokoban]== SOKOBAN_SUR_CIBLE){
           plateau[ligneSokoban][colonneSokoban] = CIBLE;
       }
       else{
           plateau[ligneSokoban][colonneSokoban] = VIDE;
       }

       if (caseDestination == CIBLE){
           plateau[nouvelleLigne][nouvelleColonne] = SOKOBAN_SUR_CIBLE;
       }
       else{
           plateau[nouvelleLigne][nouvelleColonne] = SOKOBAN;
       }

       // Mémoriser le déplacement simple
       if (direction == AVANCER){
           tabDepl[*nbDeplTotal] = DEP_HAUT;
       }
       else if (direction == RECULER){
           tabDepl[*nbDeplTotal] = DEP_BAS;
       }
       else if (direction == GAUCHE){
           tabDepl[*nbDeplTotal] = DEP_GAUCHE;
       }
       else if (direction == DROITE){
           tabDepl[*nbDeplTotal] = DEP_DROITE;
       }
       (*nbDeplTotal)++;

       (*nbDeplacements)++;
   }
   // Cas 3 : Caisse
   else if((caseDestination == CAISSE) || (caseDestination == CAISSE_SUR_CIBLE)){
       int ligneCaisse = nouvelleLigne;
       int colonneCaisse = nouvelleColonne;

       int ligneDerriereCaisse = ligneCaisse + (nouvelleLigne - ligneSokoban);
       int colonneDerriereCaisse = colonneCaisse + (nouvelleColonne - colonneSokoban);

       char caseDerriereCaisse = plateau[ligneDerriereCaisse][colonneDerriereCaisse];

       if((caseDerriereCaisse != VIDE) && (caseDerriereCaisse != CIBLE)){
           return;
       }

       // Modifier les 3 cases

       if(plateau[ligneSokoban][colonneSokoban] == SOKOBAN_SUR_CIBLE){
           plateau[ligneSokoban][colonneSokoban] = CIBLE;
       }
       else{
           plateau[ligneSokoban][colonneSokoban] = VIDE;
       }

       if (caseDestination == CAISSE_SUR_CIBLE){
           plateau[nouvelleLigne][nouvelleColonne] = SOKOBAN_SUR_CIBLE;
       }
       else{
           plateau[nouvelleLigne][nouvelleColonne] = SOKOBAN;
       }

       if (caseDerriereCaisse == CIBLE){
           plateau[ligneDerriereCaisse][colonneDerriereCaisse] = CAISSE_SUR_CIBLE;
       }
       else{
           plateau[ligneDerriereCaisse][colonneDerriereCaisse] = CAISSE;
       }

       // Mémoriser le déplacement avec caisse
       if (direction == AVANCER){
           tabDepl[*nbDeplTotal] = DEP_HAUT_CAISSE;
       }
       else if (direction == RECULER){
           tabDepl[*nbDeplTotal] = DEP_BAS_CAISSE;
       }
       else if (direction == GAUCHE){
           tabDepl[*nbDeplTotal] = DEP_GAUCHE_CAISSE;
       }
       else if (direction == DROITE){
           tabDepl[*nbDeplTotal] = DEP_DROITE_CAISSE;
       }
       (*nbDeplTotal)++;

       (*nbDeplacements)++;
   }
}

/*
 * Joue une partie en mode autonome
 * Effectue les déplacements un à un avec une pause de 250 000 microsecondes
 * Affiche le bilan final (solution ou non, nombre de déplacements)
 */
void jouerAutonome(t_plateau plateau, t_tabDeplacement deplacements, int nbDeplacements, char fichierSok[], char fichierDep[]){
    int nbDeplEffectues = 0;
    int nbDeplTotal = 0;
    t_tabDeplacement tabDeplTemp;

    afficher_entete(fichierSok, 0);
    afficher_plateau_zoom(plateau, 1);

    // Traiter chaque déplacement
    for(int i = 0; i < nbDeplacements; i++){
        char deplacement = deplacements[i];
        char direction;

        // Déterminer la direction selon le caractère
        if(deplacement == 'h' || deplacement == 'H'){
            direction = AVANCER;
        }
        else if(deplacement == 'b' || deplacement == 'B'){
            direction = RECULER;
        }
        else if(deplacement == 'g' || deplacement == 'G'){
            direction = GAUCHE;
        }
        else if(deplacement == 'd' || deplacement == 'D'){
            direction = DROITE;
        }
        else{
            continue;
        }

        // Effectuer le déplacement
        deplacer(plateau, direction, &nbDeplEffectues, tabDeplTemp, &nbDeplTotal);

        // Afficher le plateau après le déplacement
        afficher_entete(fichierSok, nbDeplEffectues);
        afficher_plateau_zoom(plateau, 1);

        // Pause de 250 000 microsecondes (1/4 de seconde)
        usleep(250000);
    }

    // Afficher le bilan
    printf("\n====================================================\n");
    if(gagne(plateau)){
        printf("La suite de deplacements %s est bien une solution pour\n", fichierDep );
        printf("la partie %s.\n", fichierSok);
        printf("Elle contient %d deplacements.\n", nbDeplacements);
    }
    else{
        printf("La suite de deplacements %s N'EST PAS une solution pour\n", fichierDep );
        printf("la partie %s.\n", fichierSok);
    }
    printf("====================================================\n");
}

/*
 * Annule le dernier déplacement effectué
 * Analyse le dernier déplacement et effectue le mouvement inverse
 */
void annuler_deplacement(t_plateau plateau, t_tabDeplacement tabDepl,
                        int *nbDeplTotal, int *nbDeplacements){
    if (*nbDeplTotal == 0){
        return;
    }

    int ligneSokoban, colonneSokoban;
    int deltaLigne = 0, deltaColonne = 0;
    bool avecCaisse = false;
    char dernierDeplacement = tabDepl[(*nbDeplTotal) - 1];

    // Déterminer le delta du déplacement à annuler
    if (dernierDeplacement == DEP_GAUCHE ||
        dernierDeplacement == DEP_GAUCHE_CAISSE){
        deltaColonne = 1;
        avecCaisse = (dernierDeplacement == DEP_GAUCHE_CAISSE);
    }
    else if (dernierDeplacement == DEP_DROITE ||
             dernierDeplacement == DEP_DROITE_CAISSE){
        deltaColonne = -1;
        avecCaisse = (dernierDeplacement == DEP_DROITE_CAISSE);
    }
    else if (dernierDeplacement == DEP_HAUT ||
             dernierDeplacement == DEP_HAUT_CAISSE){
        deltaLigne = 1;
        avecCaisse = (dernierDeplacement == DEP_HAUT_CAISSE);
    }
    else if (dernierDeplacement == DEP_BAS ||
             dernierDeplacement == DEP_BAS_CAISSE){
        deltaLigne = -1;
        avecCaisse = (dernierDeplacement == DEP_BAS_CAISSE);
    }

    trouver_sokoban(plateau, &ligneSokoban, &colonneSokoban);
    int nouvelleL = ligneSokoban + deltaLigne;
    int nouvelleC = colonneSokoban + deltaColonne;

    if (!avecCaisse){
        // Déplacement simple : juste déplacer Sokoban en arrière
        if (plateau[ligneSokoban][colonneSokoban] == SOKOBAN_SUR_CIBLE){
            plateau[ligneSokoban][colonneSokoban] = CIBLE;
        }
        else{
            plateau[ligneSokoban][colonneSokoban] = VIDE;
        }

        if (cible(plateau, nouvelleL, nouvelleC)){
            plateau[nouvelleL][nouvelleC] = SOKOBAN_SUR_CIBLE;
        }
        else{
            plateau[nouvelleL][nouvelleC] = SOKOBAN;
        }
    }
    else{
        // Déplacement avec caisse : ramener la caisse
        int ligneCaisse = ligneSokoban - deltaLigne;
        int colonneCaisse = colonneSokoban - deltaColonne;

        if (plateau[ligneCaisse][colonneCaisse] == CAISSE_SUR_CIBLE){
            plateau[ligneCaisse][colonneCaisse] = CIBLE;
        }
        else{
            plateau[ligneCaisse][colonneCaisse] = VIDE;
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

/*
 * Enregistre les déplacements dans un fichier
 * Écrit les déplacements dans le fichier spécifié
 */
void enregistrerDeplacements(t_tabDeplacement t, int nb, char fic[]){
    FILE * f;
    f = fopen(fic, "w");
    if (f == NULL){
        printf("ERREUR: impossible de creer le fichier %s\n", fic);
        return;
    }

    for(int i = 0; i < nb; i++){
        fwrite(&t[i], sizeof(char), 1, f);
    }

    fclose(f);
}

