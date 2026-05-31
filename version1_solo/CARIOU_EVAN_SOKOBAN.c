/**
* @file sokoban.c
* @brief Jeu du Sokoban en mode terminal
* @author Cariou Evan
* @version 1.0
* @date 09/11/2025
*
* Programme permettant de jouer au jeu Sokoban en mode texte.
* Le joueur doit pousser des caisses sur des cibles pour gagner.
*
*/

/* Fichiers inclus */
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>

/* Constantes de taille */
#define NB_LIGNES 12
#define NB_COLONNES 12
#define TAILLE_MAX_DEPLACEMENTS 1000

/* Types */
typedef int t_plateau[NB_LIGNES][NB_COLONNES];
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
const char AVANCER = 'z';
const char GAUCHE = 'q';
const char DROITE = 'd';
const char RECULER = 's';
const char ARRETER = 'x';
const char RECOMMENCER = 'r';
const char ZOOM_PLUS = '+';
const char ZOOM_MOINS = '-';
const char UNDO = 'u';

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
void afficher_entete(char fichier[], int nbDeplacements);
void afficher_plateau_zoom(t_plateau plateau, int echelle);
void afficher_case_zoom(char caractere, int echelle);
bool gagne(t_plateau plateau);
bool cible(t_plateau plateau, int ligne, int colonne);
void trouver_sokoban(t_plateau plateau, int *ligne, int *colonne);
void deplacer(t_plateau plateau, char direction, int *nbDeplacements,
              t_tabDeplacement tabDepl, int *nbDeplTotal);
void annuler_deplacement(t_plateau plateau, t_tabDeplacement tabDepl,
                        int *nbDeplTotal, int *nbDeplacements);
void enregistrerDeplacements(t_tabDeplacement t, int nb, char fic[]);
int kbhit();

/**
* @brief Programme principal du jeu Sokoban
* @return EXIT_SUCCESS : arrêt normal du programme
*
* Charge une partie depuis un fichier, gère la boucle de jeu
* et propose de sauvegarder en cas d'abandon
*/
int main(){
   t_plateau plateau;
   t_tabDeplacement tabdeplacement;
   char fichier[50];
   int nbDeplacements = 0;
   int nbDeplTotal = 0;
   bool partieEnCours = true;
   bool victoire = false;
   char touche;
   char fichierSauvegarde[50];
   int echelle1;
   echelle1 = 1;
   // Étape 1 : Demander le nom du fichier
   printf("Selectionner un fichier: ");
   scanf("%s", fichier);

   // Étape 2 : Charger la partie
   charger_partie(plateau, fichier);

   // Affichage initial
   afficher_entete(fichier, nbDeplacements);
   afficher_plateau_zoom(plateau, echelle1);

   // Étape 3 et 4 : Boucle de jeu
   while (partieEnCours){
       touche = '\0';
       if (kbhit()){
           touche = getchar();
       }
       else {
           usleep(10000);
           continue;
       }

       // Traiter la commande
       if (touche == AVANCER || touche == RECULER ||
           touche == GAUCHE || touche == DROITE){
           // Déplacer le sokoban
            deplacer(plateau, touche, &nbDeplacements, tabdeplacement, &nbDeplTotal);

           // Afficher seulement après un déplacement
           afficher_entete(fichier, nbDeplacements);
           afficher_plateau_zoom(plateau, echelle1);
           
           // Vérifier la victoire
           if (gagne(plateau)){
               printf("Vous avez gagne, BRAVO ! \n");
               victoire = true;
               partieEnCours = false;
           }
       }
       else if (touche == ARRETER){
           partieEnCours = false;
           victoire = false;
       }
       else if (touche == RECOMMENCER){
           printf("Voulez-vous vraiment recommencer ? (o/n) : ");
           char confirmation;
           scanf(" %c", &confirmation);
           if (confirmation == 'o' || confirmation == 'O'){
               charger_partie(plateau, fichier);
               nbDeplacements = 0;
               nbDeplTotal = 0;

                afficher_entete(fichier, nbDeplacements);
                afficher_plateau_zoom(plateau, echelle1);

           }
       }
       else if (touche == ZOOM_PLUS){
           if (echelle1 < ZOOM_MAX){
               echelle1++;
               afficher_entete(fichier, nbDeplacements);
               afficher_plateau_zoom(plateau, echelle1);
           }
       }
       else if (touche == ZOOM_MOINS){
           if (echelle1 > ZOOM_MIN){
               echelle1--;
               afficher_entete(fichier, nbDeplacements);
               afficher_plateau_zoom(plateau, echelle1);
           }
       }
       else if (touche == UNDO){
           annuler_deplacement(plateau, tabdeplacement, &nbDeplTotal,
                              &nbDeplacements);
           afficher_entete(fichier, nbDeplacements);
           afficher_plateau_zoom(plateau, echelle1);
       }
   }

   // Étape 5 : Fin de partie
   if (!victoire){
       printf("Voulez-vous sauvegarder la partie ? (o/n) : ");
       char reponse;
       scanf(" %c", &reponse);
       if (reponse == 'o' || reponse == 'O'){
           printf("Nom du fichier de sauvegarde : ");
           scanf("%s", fichierSauvegarde);
           enregistrer_partie(plateau, fichierSauvegarde);
           printf("Partie sauvegardee dans %s\n", fichierSauvegarde);
       }
   }

   // Proposition de sauvegarde des déplacements
   printf("Voulez-vous enregistrer les deplacements ? (o/n) : ");
   char reponseDep;
   scanf(" %c", &reponseDep);
   if (reponseDep == 'o' || reponseDep == 'O'){
       char fichierDep[50];
       printf("Nom du fichier de deplacements (.dep) : ");
       scanf("%s", fichierDep);
       enregistrerDeplacements(tabdeplacement, nbDeplTotal, fichierDep);
       printf("Deplacements enregistres dans %s\n", fichierDep);
   }

   return EXIT_SUCCESS;
}

/**
* @brief Charge une partie depuis un fichier
* @param plateau de type t_plateau, Entrée/Sortie : le plateau à initialiser
* @param fichier de type char[], Entrée : nom du fichier à charger
*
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

/**
* @brief Enregistre une partie dans un fichier
* @param plateau de type t_plateau, Entrée : le plateau à sauvegarder
* @param fichier de type char[], Entrée : nom du fichier de sauvegarde
*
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

/**
* @brief Affiche l'entête du jeu avec les informations
* @param fichier de type char[], Entrée : nom du fichier de la partie
* @param nbDeplacement de type int, Entrée : nombre de déplacements effectués
*
* Efface l'écran puis affiche le titre, les commandes et le compteur
*/
void afficher_entete(char fichier[], int nbDeplacement){
   system("clear");
   printf("====================================================\n");
   printf("                 SOKOBAN - %s\n", fichier);
   printf("====================================================\n");
   printf("Commandes : Z=haut, Q=gauche, S=bas, D=droite\n");
   printf("            X=arreter, R=recommencer\n");
   printf("            +=zoomer, -=dezoomer, U=annuler\n");
   printf("====================================================\n");
   printf("Nombre de deplacements : %d\n", nbDeplacement);
   printf("====================================================\n");
}

/**
* @brief Affiche une case avec zoom
* @param caractere de type char, Entrée : le caractère à afficher
* @param echelle de type int, Entrée : niveau de zoom (1 à 3)
*
* Répète le caractère selon l'échelle de zoom
*/
void afficher_case_zoom(char caractere, int echelle){
    for (int i = 0; i < echelle; i++){
        printf("%c", caractere);
    }
}

/**
* @brief Affiche le plateau de jeu avec zoom
* @param plateau de type t_plateau, Entrée : le plateau à afficher
* @param echelle de type int, Entrée : niveau de zoom (1 à 3)
*
* Affiche chaque case du plateau répétée selon l'échelle
*/
void afficher_plateau_zoom(t_plateau plateau, int echelle){
    for (int i = 0; i < NB_LIGNES; i++){
        for (int ligneRepetition = 0; ligneRepetition < echelle;
             ligneRepetition++){
            for (int j = 0; j < NB_COLONNES; j++){
                char caseActuelle = plateau[i][j];
                if (caseActuelle == CAISSE_SUR_CIBLE){
                    afficher_case_zoom(CAISSE, echelle);
                }
                else if (caseActuelle == SOKOBAN_SUR_CIBLE){
                    afficher_case_zoom(SOKOBAN, echelle);
                }
                else{
                    afficher_case_zoom(caseActuelle, echelle);
                }
            }
            printf("\n");
        }
    }
}

/**
* @brief Vérifie si la partie est gagnée
* @param plateau de type t_plateau, Entrée : le plateau à vérifier
* @return true si toutes les caisses sont sur des cibles, false sinon
*
* La partie est gagnée quand il n'y a plus de caisse hors cible
* et qu'il y a au moins une caisse sur une cible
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

bool cible(t_plateau plateau, int ligne, int colonne){
    bool resultat = false;
    if(plateau[ligne][colonne] == CIBLE || plateau[ligne][colonne] == CAISSE_SUR_CIBLE 
        || plateau[ligne][colonne] == SOKOBAN_SUR_CIBLE){
            resultat = true;
        }
        return resultat;
}


/**
* @brief Trouve la position du Sokoban sur le plateau
* @param plateau de type t_plateau, Entrée : le plateau de jeu
* @param ligne de type int*, Sortie : numéro de ligne où se trouve Sokoban
* @param colonne de type int*, Sortie : numéro de colonne où se trouve Sokoban
*
* Parcourt le plateau pour localiser le personnage Sokoban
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

/**
* @brief Déplace le Sokoban dans une direction donnée
* @param plateau de type t_plateau, Entrée/Sortie : le plateau de jeu
* @param direction de type char, Entrée : direction du déplacement (z/q/s/d)
* @param nbDeplacement de type int*, Entrée/Sortie : compteur de déplacements
*
* Gère le déplacement simple ou la poussée d'une caisse si possible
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
/**
* @brief Annule le dernier déplacement effectué
* @param plateau de type t_plateau, Entrée/Sortie : le plateau de jeu
* @param tabDepl de type t_tabDeplacement, Entrée : tableau des déplacements
* @param nbDeplTotal de type int*, Entrée/Sortie : nombre total de déplacements
* @param nbDeplacements de type int*, Entrée/Sortie : compteur de déplacements
*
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

void enregistrerDeplacements(t_tabDeplacement t, int nb, char fic[]){
    FILE * f;

    f = fopen(fic, "w");
    fwrite(t,sizeof(char), nb, f);
    fclose(f);
}

/**
* @brief Détecte si une touche a été pressée
* @return 1 si un caractère est présent, 0 sinon
*
* Met le terminal en mode non bloquant pour la lecture
*/
int kbhit(){
   int unCaractere=0;
   struct termios oldt, newt;
   int ch;
   int oldf;

   // mettre le terminal en mode non bloquant
   tcgetattr(STDIN_FILENO, &oldt);
   newt = oldt;
   newt.c_lflag &= ~(ICANON | ECHO);
   tcsetattr(STDIN_FILENO, TCSANOW, &newt);
   oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
   fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

   ch = getchar();

   // restaurer le mode du terminal
   tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
   fcntl(STDIN_FILENO, F_SETFL, oldf);
   if(ch != EOF){
       ungetc(ch, stdin);
       unCaractere=1;
   }
   return unCaractere;
}
