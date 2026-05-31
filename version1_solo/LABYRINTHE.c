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
const char JOUEUR = '@';
const char VIDE = ' ';
const char SORTIE = 'S';
const char TRESOR = 'T';
const char PIEGE = 'X';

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

/* Constantes pour le zoom */
const int ZOOM_MIN = 1;
const int ZOOM_MAX = 3;

/* Déclaration des procédures et fonctions */
void charger_labyrinthe(t_plateau plateau, char fichier[]);
void enregistrer_partie(t_plateau plateau, char fichier[]);
void afficher_entete(char fichier[], int nbDeplacements, int score);
void afficher_plateau_zoom(t_plateau plateau, int echelle);
void afficher_case_zoom(char caractere, int echelle);
bool gagne(t_plateau plateau);
void trouver_joueur(t_plateau plateau, int *ligne, int *colonne);
void deplacer(t_plateau plateau, char direction, int *nbDeplacements,
              t_tabDeplacement tabDepl, int *nbDeplTotal, int *score);
void annuler_deplacement(t_plateau plateau, t_tabDeplacement tabDepl,
                        int *nbDeplTotal, int *nbDeplacements, int *score);
void enregistrerDeplacements(t_tabDeplacement t, int nb, char fic[]);
int kbhit();

int main(){
   // Déclaration des variables du jeu
   t_plateau plateau;                    // Plateau de jeu 12x12
   t_tabDeplacement tabdeplacement;      // Historique des déplacements
   char fichier[50];                     // Nom du fichier de labyrinthe
   int nbDeplacements = 0;               // Nombre de déplacements effectués
   int nbDeplTotal = 0;                  // Nombre total de déplacements (avec annulations)
   int score = 0;                        // Score du joueur
   bool partieEnCours = true;            // État de la partie
   bool victoire = false;                // Le joueur a-t-il gagné ?
   char touche;                          // Touche pressée par le joueur
   char fichierSauvegarde[50];           // Nom du fichier de sauvegarde
   int echelle1;                         // Niveau de zoom (1, 2 ou 3)
   echelle1 = 1;

   // Étape 1 : Demander le nom du fichier
   printf("Selectionner un fichier de labyrinthe: ");
   scanf("%s", fichier);

   // Étape 2 : Charger le labyrinthe
   charger_labyrinthe(plateau, fichier);

   // Affichage initial
   afficher_entete(fichier, nbDeplacements, score);
   afficher_plateau_zoom(plateau, echelle1);

   // Étape 3 et 4 : Boucle de jeu principale
   while (partieEnCours){
       touche = '\0';
       // Vérifier si une touche a été pressée
       if (kbhit()){
           touche = getchar();
       }
       else {
           usleep(10000);  // Attendre 10ms avant de revérifier
           continue;
       }

       // Traiter la commande
       if (touche == AVANCER || touche == RECULER ||
           touche == GAUCHE || touche == DROITE){
           // Déplacer le joueur
            deplacer(plateau, touche, &nbDeplacements, tabdeplacement,
                    &nbDeplTotal, &score);

           // Afficher seulement après un déplacement
           afficher_entete(fichier, nbDeplacements, score);
           afficher_plateau_zoom(plateau, echelle1);

           // Vérifier la victoire
           if (gagne(plateau)){
               printf("Vous avez trouve la sortie ! BRAVO ! \n");
               printf("Score final : %d points\n", score);
               printf("Nombre de deplacements : %d\n", nbDeplacements);
               victoire = true;
               partieEnCours = false;
           }
       }
       else if (touche == ARRETER){
           // Quitter le jeu sans gagner
           partieEnCours = false;
           victoire = false;
       }
       else if (touche == RECOMMENCER){
           // Demander confirmation avant de recommencer
           printf("Voulez-vous vraiment recommencer ? (o/n) : ");
           char confirmation;
           scanf(" %c", &confirmation);
           if (confirmation == 'o' || confirmation == 'O'){
               // Recharger le labyrinthe et réinitialiser les compteurs
               charger_labyrinthe(plateau, fichier);
               nbDeplacements = 0;
               nbDeplTotal = 0;
               score = 0;

                afficher_entete(fichier, nbDeplacements, score);
                afficher_plateau_zoom(plateau, echelle1);

           }
       }
       else if (touche == ZOOM_PLUS){
           // Augmenter le zoom (max 3)
           if (echelle1 < ZOOM_MAX){
               echelle1++;
               afficher_entete(fichier, nbDeplacements, score);
               afficher_plateau_zoom(plateau, echelle1);
           }
       }
       else if (touche == ZOOM_MOINS){
           // Diminuer le zoom (min 1)
           if (echelle1 > ZOOM_MIN){
               echelle1--;
               afficher_entete(fichier, nbDeplacements, score);
               afficher_plateau_zoom(plateau, echelle1);
           }
       }
       else if (touche == UNDO){
           // Annuler le dernier déplacement
           annuler_deplacement(plateau, tabdeplacement, &nbDeplTotal,
                              &nbDeplacements, &score);
           afficher_entete(fichier, nbDeplacements, score);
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

// Fonction pour charger un labyrinthe depuis un fichier
void charger_labyrinthe(t_plateau plateau, char fichier[]){
   FILE * f;
   char finDeLigne;

   // Ouvrir le fichier en mode lecture
   f = fopen(fichier, "r");
   if (f==NULL){
       printf("ERREUR SUR FICHIER");
       exit(EXIT_FAILURE);
   } else {
       // Lire ligne par ligne le plateau
       for (int ligne=0 ; ligne<NB_LIGNES ; ligne++){
           // Lire caractère par caractère
           for (int colonne=0 ; colonne<NB_COLONNES ; colonne++){
               fread(&plateau[ligne][colonne], sizeof(char), 1, f);
           }
           // Lire le saut de ligne
           fread(&finDeLigne, sizeof(char), 1, f);
       }
       fclose(f);
   }
}

// Fonction pour enregistrer l'état actuel du plateau dans un fichier
void enregistrer_partie(t_plateau plateau, char fichier[]){
   FILE * f;
   char finDeLigne='\n';

   // Ouvrir le fichier en mode écriture
   f = fopen(fichier, "w");
   // Écrire ligne par ligne le plateau
   for (int ligne=0 ; ligne<NB_LIGNES ; ligne++){
       for (int colonne=0 ; colonne<NB_COLONNES ; colonne++){
           fwrite(&plateau[ligne][colonne], sizeof(char), 1, f);
       }
       // Ajouter un saut de ligne
       fwrite(&finDeLigne, sizeof(char), 1, f);
   }
   fclose(f);
}

// Fonction pour afficher l'entête du jeu avec les informations
void afficher_entete(char fichier[], int nbDeplacement, int score){
   system("clear");  // Effacer l'écran
   printf("====================================================\n");
   printf("              LABYRINTHE - %s\n", fichier);
   printf("====================================================\n");
   printf("Legende : @ = Joueur, S = Sortie, T = Tresor (+10pts)\n");
   printf("          X = Piege (-5pts), # = Mur\n");
   printf("====================================================\n");
   printf("Commandes : Z=haut, Q=gauche, S=bas, D=droite\n");
   printf("            X=arreter, R=recommencer\n");
   printf("            +=zoomer, -=dezoomer, U=annuler\n");
   printf("====================================================\n");
   printf("Deplacements : %d  |  Score : %d points\n", nbDeplacement, score);
   printf("====================================================\n");
}

// Fonction pour afficher une case avec effet de zoom
void afficher_case_zoom(char caractere, int echelle){
    // Répéter le caractère selon le niveau de zoom
    for (int i = 0; i < echelle; i++){
        printf("%c", caractere);
    }
}

// Fonction pour afficher tout le plateau avec zoom
void afficher_plateau_zoom(t_plateau plateau, int echelle){
    // Parcourir chaque ligne du plateau
    for (int i = 0; i < NB_LIGNES; i++){
        // Répéter chaque ligne selon le zoom vertical
        for (int ligneRepetition = 0; ligneRepetition < echelle;
             ligneRepetition++){
            // Afficher chaque case de la ligne
            for (int j = 0; j < NB_COLONNES; j++){
                char caseActuelle = plateau[i][j];
                afficher_case_zoom(caseActuelle, echelle);
            }
            printf("\n");
        }
    }
}

// Fonction pour vérifier si le joueur a gagné
bool gagne(t_plateau plateau){
    // Parcourir tout le plateau
    for(int i=0; i<NB_LIGNES; i++){
        for(int j=0; j<NB_COLONNES; j++){
            // Si on trouve encore le joueur, il n'a pas gagné
            if (plateau[i][j] == JOUEUR){
                return false;
            }
        }
    }
    // Le joueur n'est plus sur le plateau = il a atteint la sortie
    return true;
}

// Fonction pour trouver la position du joueur sur le plateau
void trouver_joueur(t_plateau plateau, int *ligne, int *colonne){
    // Parcourir tout le plateau
    for(int i=0; i<NB_LIGNES; i++){
        for(int j=0; j<NB_COLONNES; j++){
            // Si on trouve le joueur
            if(plateau[i][j] == JOUEUR){
                *ligne = i;      // Retourner sa ligne
                *colonne = j;    // Retourner sa colonne
                return;
            }
        }
    }
}

// Fonction principale pour déplacer le joueur
void deplacer(t_plateau plateau, char direction, int *nbDeplacements,
              t_tabDeplacement tabDepl, int *nbDeplTotal, int *score){
   int ligneJoueur;
   int colonneJoueur;
   int nouvelleColonne;
   int nouvelleLigne;

   // Trouver où se trouve le joueur actuellement
   trouver_joueur(plateau, &ligneJoueur, &colonneJoueur);
   nouvelleColonne = colonneJoueur;
   nouvelleLigne = ligneJoueur;

   // Calculer la nouvelle position selon la direction
   if (direction == AVANCER){
       nouvelleLigne--;  // Aller vers le haut
   }
   else if(direction == RECULER){
       nouvelleLigne++;  // Aller vers le bas
   }
   else if(direction == GAUCHE){
       nouvelleColonne--;  // Aller à gauche
   }
   else if(direction == DROITE){
       nouvelleColonne++;  // Aller à droite
   }
   else{
       return;  // Direction invalide
   }

   // Regarder ce qu'il y a sur la case de destination
   char caseDestination = plateau[nouvelleLigne][nouvelleColonne];

   // Cas 1 : C'est un mur - impossible de passer
   if (caseDestination == MUR){
       return;
   }

   // Cas 2 : Case vide, sortie, trésor ou piège - on peut se déplacer
   if((caseDestination == VIDE) || (caseDestination == SORTIE) ||
      (caseDestination == TRESOR) || (caseDestination == PIEGE)){

       // Gérer le score selon le type de case
       if (caseDestination == TRESOR){
           (*score) += 10;  // Bonus pour un trésor
       }
       else if (caseDestination == PIEGE){
           (*score) -= 5;   // Malus pour un piège
       }

       // Vider la case actuelle du joueur
       plateau[ligneJoueur][colonneJoueur] = VIDE;

       if (caseDestination == SORTIE){
           // Le joueur disparaît car il a atteint la sortie
           plateau[nouvelleLigne][nouvelleColonne] = SORTIE;
       }
       else{
           // Placer le joueur sur la nouvelle case
           plateau[nouvelleLigne][nouvelleColonne] = JOUEUR;
       }

       // Mémoriser le déplacement dans l'historique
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

       // Incrémenter le compteur de déplacements
       (*nbDeplacements)++;
   }
}

// Fonction pour annuler le dernier déplacement
void annuler_deplacement(t_plateau plateau, t_tabDeplacement tabDepl,
                        int *nbDeplTotal, int *nbDeplacements, int *score){
    // Si aucun déplacement à annuler
    if (*nbDeplTotal == 0){
        return;
    }

    int ligneJoueur, colonneJoueur;
    int deltaLigne = 0, deltaColonne = 0;
    // Récupérer le dernier déplacement effectué
    char dernierDeplacement = tabDepl[(*nbDeplTotal) - 1];

    // Déterminer le delta du déplacement à annuler (mouvement inverse)
    if (dernierDeplacement == DEP_GAUCHE){
        deltaColonne = 1;  // Pour annuler un déplacement à gauche, on va à droite
    }
    else if (dernierDeplacement == DEP_DROITE){
        deltaColonne = -1;  // Pour annuler un déplacement à droite, on va à gauche
    }
    else if (dernierDeplacement == DEP_HAUT){
        deltaLigne = 1;  // Pour annuler un déplacement vers le haut, on va vers le bas
    }
    else if (dernierDeplacement == DEP_BAS){
        deltaLigne = -1;  // Pour annuler un déplacement vers le bas, on va vers le haut
    }

    // Trouver la position actuelle du joueur
    trouver_joueur(plateau, &ligneJoueur, &colonneJoueur);
    int nouvelleL = ligneJoueur + deltaLigne;
    int nouvelleC = colonneJoueur + deltaColonne;

    // Sauvegarder le type de case actuelle avant de bouger
    char caseActuelle = plateau[ligneJoueur][colonneJoueur];

    // Déplacer le joueur en arrière
    plateau[ligneJoueur][colonneJoueur] = VIDE;
    plateau[nouvelleL][nouvelleC] = JOUEUR;

    // Note: pour un vrai undo complet, il faudrait sauvegarder l'état précédent
    // pour restaurer le score et les trésors/pièges

    // Décrémenter les compteurs
    (*nbDeplTotal)--;
    (*nbDeplacements)--;
}

// Fonction pour enregistrer l'historique des déplacements dans un fichier
void enregistrerDeplacements(t_tabDeplacement t, int nb, char fic[]){
    FILE * f;

    // Ouvrir le fichier en mode écriture binaire
    f = fopen(fic, "w");
    // Écrire tous les déplacements d'un coup
    fwrite(t,sizeof(char), nb, f);
    fclose(f);
}

// Fonction pour détecter si une touche a été pressée (sans bloquer)
int kbhit(){
   int unCaractere=0;
   struct termios oldt, newt;
   int ch;
   int oldf;

   // Mettre le terminal en mode non bloquant
   tcgetattr(STDIN_FILENO, &oldt);  // Sauvegarder les paramètres actuels
   newt = oldt;
   newt.c_lflag &= ~(ICANON | ECHO);  // Désactiver le mode canonique et l'écho
   tcsetattr(STDIN_FILENO, TCSANOW, &newt);  // Appliquer les nouveaux paramètres
   oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
   fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);  // Mode non bloquant

   // Essayer de lire un caractère
   ch = getchar();

   // Restaurer le mode du terminal
   tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
   fcntl(STDIN_FILENO, F_SETFL, oldf);

   // Si un caractère a été lu
   if(ch != EOF){
       ungetc(ch, stdin);  // Remettre le caractère dans le buffer
       unCaractere=1;
   }
   return unCaractere;  // Retourne 1 si touche pressée, 0 sinon
}
