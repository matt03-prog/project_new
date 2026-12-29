#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "simulation.h"

// Assegniamo numeri diversi a ogni sito e componente.
// Uno scambio tra gli indici I e k non passerebbe inosservato.
static double test_velocity(int I, int k) {
    return 0.01 * (k + 1) - 0.0001 * I;
}

static void check_fields(int D, int Q) {
    geometry_t g = {0};
    LBM_t lbm = {0};
    fields_t fields = {0};
    int N[] = {7, 5, 3};

    create_geometry(&g, D);
    set_geometry(&g, N);
    create_LBM(D, Q, 1.0, &lbm);
    create_fields(&g, &lbm, &fields);

    for (int I = 0; I < g.N_tot; I++) {
        fields.rho[I] = 1.0 + 0.001 * I;
        for (int k = 0; k < D; k++) {
            fields.u[k * g.N_tot + I] = test_velocity(I, k);
        }
    }

    // Da rho e u calcoliamo le popolazioni, poi ricostruiamo rho e u.
    // Nessun passo temporale tra le due operazioni.
    initialize_pop_eq(&g, &lbm, &fields);
    macroscopic_fields(&fields, &g, &lbm);

    for (int I = 0; I < g.N_tot; I++) {
        double expected = 1.0 + 0.001 * I;
        if (fabs(fields.rho[I] - expected) > 1e-12) {
            fprintf(stderr, "Error: wrong density at site %d.\n", I);
            exit(EXIT_FAILURE);
        }
        for (int k = 0; k < D; k++) {
            double u = fields.u[k * g.N_tot + I];
            if (!isfinite(u) || fabs(u - test_velocity(I, k)) > 1e-12) {
                fprintf(stderr, "Error: wrong velocity at site %d, component %d.\n", I, k);
                exit(EXIT_FAILURE);
            }
        }
    }

    destroy_fields(&fields);
    destroy_LBM(&lbm);
    destroy_geometry(&g);
    printf("D%dQ%d: density and velocity recovered.\n", D, Q);
}

int main(void) {
    check_fields(1, 3);
    check_fields(2, 5);
    check_fields(2, 9);
    check_fields(3, 19);
    check_fields(3, 27);
    return EXIT_SUCCESS;
}
