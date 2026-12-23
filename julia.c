#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <string.h>

const int taille = 10000;
int size_by_thread = taille;
int who_is_last_thread = 0; // in order to product the whole matrix (if taille % size_by_thread != 0 => few lines/col won't be treated)

const int xmin = -1;
const int xmax = 1;
const int ymin = -1;
const int ymax = 1;
const int iterationmax = 1000;

const double a = -0.8;
const double b = 0.156;

typedef struct {
    int R;
    int G;
    int B;
} pixel;

typedef struct {
    pixel *pixels; // the whole matrix
    int start; // where the thread begins
} thread_struct;

void write_image_ppm(pixel *pixels) {
    if (!pixels) {
        return;
    }
    FILE *fptr;
    
    fptr = fopen("rendu.ppm", "w");

    if (fptr == NULL) {
        perror("Erreur lors de l'ouverture du fichier");
        return;
    }

    fprintf(fptr, "P3\n");
    fprintf(fptr, "%d %d\n", taille, taille);
    fprintf(fptr, "255\n");

    for (int line = 0; line < taille; ++line) {
        for (int col = 0; col < taille; ++col) {
            fprintf(fptr, "%d %d %d\n",
                pixels[col + (line * taille)].R,
                pixels[col + (line * taille)].G,
                pixels[col + (line * taille)].B);
        }
    }

    fclose(fptr); 
}

pixel *julia_ite() {
    pixel *pixels = malloc(sizeof(pixel) * taille * taille);
    int which_pixel = 0;
    for (int line = 0 ; line < taille ; ++line) {
        for (int col = 0 ; col < taille ; ++col) {
            int i = 1;
            double x = xmin + (double)col*(xmax-xmin)/taille;
            double y = ymax - (double)line*(ymax-ymin)/taille;

            which_pixel = line + (col * taille); // pixels[col,line] = (0,0,0) in python

            while ((i<=iterationmax) && ((x*x + y*y)<=4)) {
                double temp = x*x - y*y + a;
                y = 2*x*y + b;
                x = temp;

                ++i;   
            }
            if ((i>iterationmax) && ((x*x + y*y)<=4)) {
                pixels[which_pixel].R = 0;
                pixels[which_pixel].G = 0;
                pixels[which_pixel].B = 0;
            } else {
                pixels[which_pixel].R = (4*i)%256;
                pixels[which_pixel].G = (2*i)%256;
                pixels[which_pixel].B = (6*i)%256;
            }
        }
    }
    return pixels;
}

void *thread_work_line(void *th_struct) {
    thread_struct *th_st = (thread_struct *) th_struct;
    int which_pixel = 0;
    char amIlast = th_st->start == who_is_last_thread ? 1 : 0;
    int size = (!amIlast) ? th_st->start + size_by_thread : size_by_thread + (taille - (who_is_last_thread + size_by_thread));
    // size is the portion of pixels a thread will product
    // if im the last thread and the matrix % nb_thread != 0 
    // then in order to product the whole matrix
    // i shall product the last few pixels not treated
    // ie : thread 1 is 1 and thread 2 is 2 :
    // [1] [1] [1]
    // [2] [2] [2]
    // [2] [2] [2]
    // otherwise, without these operations for the last thread,
    // last line won't be treated.
    for (int line = th_st->start ; line < size ; ++line) {
        for (int col = 0 ; col < taille ; ++col) {
            int i = 1;
            double x = xmin + (double)col*(xmax-xmin)/taille;
            double y = ymax - (double)line*(ymax-ymin)/taille;

            which_pixel = line + (col * taille); // pixels[col,line] = (0,0,0) in python

            while ((i<=iterationmax) && ((x*x + y*y)<=4)) {
                double temp = x*x - y*y + a;
                y = 2*x*y + b;
                x = temp;

                ++i;   
            }
            if ((i>iterationmax) && ((x*x + y*y)<=4)) {
                th_st->pixels[which_pixel].R = 0;
                th_st->pixels[which_pixel].G = 0;
                th_st->pixels[which_pixel].B = 0;
            } else {
                th_st->pixels[which_pixel].R = (4*i)%256;
                th_st->pixels[which_pixel].G = (2*i)%256;
                th_st->pixels[which_pixel].B = (6*i)%256;
            }   
        }
    }
    pthread_exit(EXIT_SUCCESS);
}

/*
    Bon, diviser les colonnes pour les threads 
*/
void *thread_work_col(void *th_struct) {
    thread_struct *th_st = (thread_struct *) th_struct;
    int which_pixel = 0;
    char amIlast = th_st->start == who_is_last_thread ? 1 : 0;
    int size = (!amIlast) ? th_st->start + size_by_thread : th_st->start + size_by_thread + (taille - (who_is_last_thread + size_by_thread));
    // size is the portion of pixels a thread will product
    // if im the last thread and the matrix % nb_thread != 0 
    // then in order to product the whole matrix
    // i shall product the last few pixels not treated
    // ie : thread 1 is 1 and thread 2 is 2 :
    // [1] [2] [2]
    // [1] [2] [2]
    // [1] [2] [2]
    // otherwise, without these operations for the last thread,
    // last column won't be treated.

    for (int line = 0 ; line < taille ; ++line) { // every line
        for (int col = th_st->start ; col < size ; ++col) { // portion of columns
            int i = 1;
            double x = xmin + (double)col*(xmax-xmin)/taille;
            double y = ymax - (double)line*(ymax-ymin)/taille;

            which_pixel = line + (col * taille); // pixels[col,line] = (0,0,0) in python

            while ((i<=iterationmax) && ((x*x + y*y)<=4)) {
                double temp = x*x - y*y + a;
                y = 2*x*y + b;
                x = temp;

                ++i;   
            }
            if ((i>iterationmax) && ((x*x + y*y)<=4)) {
                th_st->pixels[which_pixel].R = 0;
                th_st->pixels[which_pixel].G = 0;
                th_st->pixels[which_pixel].B = 0;
            } else {
                th_st->pixels[which_pixel].R = (4*i)%256;
                th_st->pixels[which_pixel].G = (2*i)%256;
                th_st->pixels[which_pixel].B = (6*i)%256;
            }
        }
    }

    //return (void *) &(th_st->pixels);
    pthread_exit(EXIT_SUCCESS);
}

pixel *julia_threaded(int nb_thread, void *(*fnct)(void *), int method) {
    size_by_thread = taille / nb_thread;
    who_is_last_thread = size_by_thread * (nb_thread - 1);

    pixel *pixels = malloc(sizeof(pixel) * taille * taille);
    if (!pixels) {
        perror("Erreur allocation mémoire tableau 1d");
        exit(EXIT_FAILURE);
    }

    pthread_t threads[nb_thread];
    thread_struct th_st[nb_thread];
    int start = 0;

    for (int i = 0 ; i < nb_thread ; ++i) {
        start = i * size_by_thread;
        // if (method == 1) { // by line
        //     th_st[i].pixels = &(pixels[start * taille]);
        // }
        // if (method == 2) { // by col
        //     th_st[i].pixels = pixels;
        // } Mise en commentaire apres réalisation qu'en fait on produisait [col][ligne] et non l'inverse
        th_st[i].pixels = pixels;
        th_st[i].start = start;
        
        pthread_create(&(threads[i]), NULL, fnct, (void *) &(th_st[i]));
    }
    for (int i = 0 ; i < nb_thread ; ++i) {
        pthread_join(threads[i], NULL);
    }
    return pixels;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        perror("usage : ./julia nb_thread method save_image (w/n)\nWhere method is : \n\t0 : Iterative \n\t1 : threaded by line\n\t2 : threaded by col\n");
        exit(1);
    }
    int nb_thread = atoi(argv[1]);
    if (!(0 < nb_thread && nb_thread <= 16)) {
        perror("Votre nombre de threads doit etre supérieur à 0 et inférieur à 16");
        exit(1);
    }

    pixel *pixels = NULL;
    char texte[250];
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    sprintf((texte), "%d-%02d-%02d %02d:%02d:%02d - ", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    sprintf(&(texte[strlen(texte)]), "%d * %d pixels - ", taille, taille);
    sprintf(&(texte[strlen(texte)]), "Méthode utilisée : ");
    time_t time_start, time_end;
    time_start = time(NULL);

    switch (atoi(argv[2]))
    {
    case 0:
        sprintf(&(texte[strlen(texte)]), "itératif ");
        pixels = julia_ite();
        break;
    case 1:
        sprintf(&(texte[strlen(texte)]), "%d thread sur portion de lignes entières ", nb_thread);
        pixels = julia_threaded(nb_thread, thread_work_line, 1);
        break;
    case 2:
        sprintf(&(texte[strlen(texte)]), "%d thread sur portion de colonnes entières ", nb_thread);
        pixels = julia_threaded(nb_thread, thread_work_col, 2);
        break;
    default:
        break;
    }
    if (pixels) {
        if (argv[3][0] == 'w') {
            write_image_ppm(pixels);
        }
        time_end = time(NULL);
        double tpsExec = difftime(time_end, time_start);
        printf("Temps exécution : %fs\n", tpsExec);
        sprintf(&(texte[strlen(texte)]), "Temps exécution : %fs", tpsExec);
        FILE *fptr;
    
        fptr = fopen("exec_time.txt", "aw"); // logs

        if (fptr == NULL) {
            perror("Erreur lors de l'ouverture du fichier");
            return 1;
        }

        fprintf(fptr, "%s\n", texte);

        free(pixels);
    }    

    return 0;
}


/*
    Pour etre efficace (cache miss), inverser la matrice (pour que les colonnes soient traiter comme des lignes) puis reinverser
*/
// void col_to_line_matrix(pixel **pixels) {
//     if (!pixels) {
//         return;
//     }
//     pixel tmp;

//     for (int line = 0; line < taille; ++line) {
//         for (int col = line + 1; col < taille; ++col) {
//             tmp = pixels[line][col];
//             pixels[line][col] = pixels[col][line];
//             pixels[col][line] = tmp;
//         }
//     }
// }
// void *thread_work_col(void *th_struct) {
//     thread_struct *th_st = (thread_struct *) th_struct;

//     for (int col = 0 ; col < size_by_thread ; ++col) {
//         int i = 1;
//         double x = xmin + (double)col*(xmax-xmin)/taille;
//         double y = ymax - (double)th_st->line_if_thread_by_col*(ymax-ymin)/taille;

//         while ((i<=iterationmax) && ((x*x + y*y)<=4)) {
//             double temp = x*x - y*y + a;
//             y = 2*x*y + b;
//             x = temp;

//             ++i;   
//         }
//         if ((i>iterationmax) && ((x*x + y*y)<=4)) {
//             th_st->pixels[th_st->line_if_thread_by_col][col].R = 0;
//             th_st->pixels[th_st->line_if_thread_by_col][col].G = 0;
//             th_st->pixels[th_st->line_if_thread_by_col][col].B = 0;
//         } else {
//             th_st->pixels[th_st->line_if_thread_by_col][col].R = (4*i)%256;
//             th_st->pixels[th_st->line_if_thread_by_col][col].G = (2*i)%256;
//             th_st->pixels[th_st->line_if_thread_by_col][col].B = (6*i)%256;
//         }
//     }
//     return (void *) &(th_st->pixels);
// }