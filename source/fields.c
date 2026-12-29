#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "fields.h"
#include "geometry.h"

void create_fields(const geometry_t *g, const LBM_t *lbm, fields_t *fields) {
    if (g == NULL || lbm == NULL || fields == NULL) {
        fprintf(stderr, "Error: g, lbm and fields must not be NULL.\n");
        exit(EXIT_FAILURE);
    }
    
    if (g->D <= 0 || g->N_tot <= 0 || lbm->Q <= 0) {
        fprintf(stderr, "Error: D, N_tot and Q must be positive.\n");
        exit(EXIT_FAILURE);
    }
    
    if (g->D != lbm->D) {
        fprintf(stderr, "Error: geometry and LBM dimensions do not match.\n");
        exit(EXIT_FAILURE);
    }

    fields->rho = (double *)calloc((size_t)g->N_tot, sizeof(double));
    fields->u = (double *)calloc((size_t)g->N_tot * g->D, sizeof(double));
    fields->pop = (double *)calloc((size_t)lbm->Q * g->N_tot, sizeof(double));

    if (fields->rho == NULL || fields->u == NULL || fields->pop == NULL) {
        fprintf(stderr, "Error: could not allocate memory.\n");
        destroy_fields(fields);
        exit(EXIT_FAILURE);
    }
}

void destroy_fields(fields_t *fields) {
    if (fields == NULL) {
        fprintf(stderr, "Error: fields must not be NULL.\n");
        exit(EXIT_FAILURE);
    }

    free(fields->rho);
    free(fields->u);
    free(fields->pop);
    *fields = (fields_t){0}; //perchè free libera solo la memoria ma lascia dangling pointer, così vengono rimessi a NULL tutti i puntatori 
}

void macroscopic_fields(fields_t *fields, const geometry_t *g, const LBM_t *lbm) {
    if (lbm == NULL || fields == NULL || g == NULL) {
        fprintf(stderr, "Error: lbm, fields and g must not be NULL.\n");
        exit(EXIT_FAILURE);
    }

    if (fields->rho == NULL) {
        fprintf(stderr, "Error: rho not allocated.\n");
        exit(EXIT_FAILURE);
    }
    if (fields->u == NULL) {
        fprintf(stderr, "Error: u not allocated.\n");
        exit(EXIT_FAILURE);
    }

    if (lbm->c == NULL) {
        fprintf(stderr, "Error: c not allocated.\n");
        exit(EXIT_FAILURE);
    }
    if (fields->pop == NULL) {
        fprintf(stderr, "Error: pop not allocated.\n");
        exit(EXIT_FAILURE);
    }


    int D = g->D;
    int Q = lbm->Q;
    int N_tot = g->N_tot;

    for (int I = 0; I < N_tot; I++) {
        // Accumulatori locali per il sito I.
        double rho = 0;
        double mom[D];
        for (int k = 0; k < D; k++) {
            mom[k] = 0.0;
        }

        for (int q = 0; q < Q; q++) {
            size_t J = (size_t)q * N_tot + I;
            double f = fields->pop[J];
            rho += f;

            for (int k = 0; k < D; k++) {
                mom[k] += lbm->c[q*D + k] * f;
            }
        }

        if (!isfinite(rho) || rho <= 0) {
            fprintf(stderr, "Error: density must be positive.\n");
            exit(EXIT_FAILURE);
        }

        // Solo dopo la somma sulle Q direzioni possiamo dividere per rho.
        fields->rho[I] = rho;

        for (int k = 0; k < D; k++) {
            fields->u[(size_t)k*N_tot + I] = mom[k] / rho;
        }
    }

}

