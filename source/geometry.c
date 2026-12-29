#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "geometry.h"

// Funzione creazione geometria per allocare la memoria
void create_geometry(geometry_t *g, int D) {

    if (g == NULL) {
        fprintf(stderr, "Error: g not allocated.\n");
        exit(EXIT_FAILURE);
    }

    if (D <= 0) {
        fprintf(stderr, "Error: D must be positive integer.\n");
        exit(EXIT_FAILURE);
    }

    g->D = D;

    g->N = malloc(D * sizeof(int));

    if (g->N == NULL) {
        fprintf(stderr, "Error: could not allocate memory.\n");
        exit(EXIT_FAILURE);
    }
}

// Funzione per assegnare i valori di N[i] e N_tot, metto const int *N perchè tanto deve rimanere sempre uguale
void set_geometry(geometry_t *g, const int *N) {

    if (g == NULL) {
        fprintf(stderr, "Error: g not allocated.\n");
        exit(EXIT_FAILURE);
    }

    if (g->D <= 0) {
        fprintf(stderr, "Error: D must be positive integer.\n");
        exit(EXIT_FAILURE);
    }

    if (N == NULL) {
        fprintf(stderr, "Error: N not allocated.\n");
        exit(EXIT_FAILURE);
    }

    if (g->N == NULL) {
        fprintf(stderr, "Error: geometry has not been initialized. Call create_geometry first.\n");
        exit(EXIT_FAILURE);
    }

    // Assegno i valori di N e calcolo N totale + check
    int N_tot = 1;

    for (int i = 0; i < g->D; i++) {

        if (N[i] <= 0) {
            fprintf(stderr, "Error: N[i] must be positive integer.\n");
            exit(EXIT_FAILURE);
        }

        if (N_tot > INT_MAX / N[i]) {
            fprintf(stderr, "Error: the lattice has too many sites for int indices.\n");
            exit(EXIT_FAILURE);
        }

        g->N[i] = N[i];
        N_tot *= N[i];
    }

    g->N_tot = N_tot;
}

// Liberare memoria
void destroy_geometry(geometry_t *g) {

    if (g == NULL) {
        fprintf(stderr, "Error: g not allocated.\n");
        exit(EXIT_FAILURE);
    }

    free(g->N);
    *g = (geometry_t){0};
}


int safe_mod(int x, int N, int c_i) {

    if (N <= 0) {
        fprintf(stderr, "Error: insert number of sites N in the direction chosen, N must be positive.\n");
        exit(EXIT_FAILURE);
    }

    if (x >= N || x < 0) {
        fprintf(stderr, "Error: coordinate must be in range [0,N).\n");
        exit(EXIT_FAILURE);
    }

    if (c_i != 1 && c_i != -1 && c_i != 0) {
        fprintf(stderr, "Error: c_i must be 0, +1 or -1.\n");
        exit(EXIT_FAILURE);
    }

    // x_new è nel range [-1, N]
    int x_new = x + c_i;

    if (x_new < 0) {
        x_new += N;
    } else if (x_new >= N) {
        x_new -= N;
    }

    return x_new;
}

int lexi(const geometry_t *g, const int *x){
    if (x == NULL || g == NULL || g->N == NULL || g->D < 1) {
        fprintf(stderr, "Error: memory not allocated, check allocation or initialization.\n");
        exit(EXIT_FAILURE);
    }
    //controllo che le coordinate sono nel range giusto
    for (int i = 0; i < g->D; i++) {
        if (x[i] < 0 || x[i] >= g->N[i]) {
            fprintf(stderr, "Error: the coordinate must be in the lattice range.\n"); 
            exit(EXIT_FAILURE);
        }
    }

    int I = x[0];
    int prod = 1;
    for (int j = 0; j < g->D-1; j++) {
        prod *= g->N[j];
        I += prod * x[j+1];
    }
    return I;
}

void inverse_lexi(const geometry_t *g, int index, int *x){
    if (g == NULL || x == NULL || g->N == NULL ||  index < 0 || index >= g->N_tot) {
        fprintf(stderr, "Error: memory not allocated, check allocation or initialization or index out of bound.\n");
        exit(EXIT_FAILURE);
    }   
    int i = index;
    for (int j = 0; j < g->D; j++) {
        x[j] = i % g->N[j];
        i /= g->N[j];
    }
}
