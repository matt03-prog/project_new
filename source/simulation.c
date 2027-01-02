#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "simulation.h"
#include "diagnostic.h"
#include "paraview.h"

void initialize_pop_eq(const geometry_t *g, const LBM_t *lbm, fields_t *fields) {
    if (g == NULL || lbm == NULL || fields == NULL ||
            fields->rho == NULL || fields->u == NULL || fields->pop == NULL ||
            lbm->c == NULL || lbm->w == NULL) {
        fprintf(stderr, "Error: geometry, model or fields not initialized.\n");
        exit(EXIT_FAILURE);
    }

    int N_tot = g->N_tot;
    int D = g->D;

    for (int I = 0; I < N_tot; I++) {
        // La norma della velocità è la stessa per tutte le direzioni q.
        double u2 = 0.0;
        for (int k = 0; k < D; k++) {
            double uk = fields->u[(size_t)k * N_tot + I];
            u2 += uk * uk;
        }

        for (int q = 0; q < lbm->Q; q++) {
            // Il prodotto c_q · u varia con q. Ripartiamo da zero ogni volta.
            double cu = 0.0;
            for (int k = 0; k < D; k++) {
                cu += lbm->c[q * D + k] * fields->u[(size_t)k * N_tot + I];
            }
            size_t J = (size_t)q * N_tot + I;
            fields->pop[J] = equilibrium(fields->rho[I], lbm->w[q], cu, u2);
        }
    }
}

// Aggiorniamo una sola popolazione, quella che parte dal sito I in direzione q.
void stream_coll(const LBM_t *lbm, const fields_t *fields,const geometry_t *g,
        int I, double *pop_next, double omega, double omega_c, double u2, int coord[3]) {

    int D = lbm->D;
    int N_tot = g->N_tot;

    int coord_new[D];

    for(int q = 0; q < lbm->Q; q++){
        double cu = 0.0;

        for (int k = 0; k < D; k++) {
            double uk = fields->u[(size_t)k * N_tot + I];
            int ck = lbm->c[q * D + k];
            cu += ck * uk;

            coord_new[k] = safe_mod(coord[k], g->N[k], ck);
        }


        // Collisione nel sito di partenza. omega_c = 1 - omega.
        size_t J = (size_t)q * N_tot + I;
        double f_eq = equilibrium(fields->rho[I], lbm->w[q], cu, u2);
        double f_post = omega_c * fields->pop[J] + omega * f_eq;

        // Streaming. Cambia il sito, mentre q rimane la stessa.
        int I_new = lexi(g, coord_new);
        size_t J_new = (size_t)q * N_tot + I_new;
        pop_next[J_new] = f_post;
    }
}

void one_step(const LBM_t *lbm, fields_t *fields, const geometry_t *g,
        double *pop_next, double omega, double omega_c, int step) {
    int D = lbm->D;
    int N_tot = g->N_tot;

    for (int I = 0; I < N_tot; I++) {

        if (step != 0){
            macroscopic_fields(fields, g, lbm, I);
        }

        double u2 = 0.0;

        for (int k = 0; k < D; k++) {
            double uk = fields->u[(size_t)k * N_tot + I];
            u2 += uk * uk;
        }


        int coord[3];
        inverse_lexi(g, I, coord);

        stream_coll(lbm, fields, g, I, pop_next, omega, omega_c, u2, coord);
    }
}

void time_evolution(const LBM_t *lbm, fields_t *fields, const geometry_t *g,
        int n_steps, int print_every, int paraview_every) {

    //checks
    if (!lbm || !fields || !g || n_steps <= 0 || print_every <= 0 || paraview_every < 0) {
        fprintf(stderr, "Error: invalid arguments in time_evolution.\n");
        exit(EXIT_FAILURE);
    }

    // Queste quantità restano costanti durante tutta la simulazione.
    double omega = 1.0 / lbm->tau;
    double omega_c = 1.0 - omega;
    double rate = decay_rate(g, lbm);

    // Allochiamo il secondo buffer una sola volta.
    size_t count = (size_t)lbm->Q * g->N_tot;
    double *pop_next = malloc(count * sizeof(double));
    if (pop_next == NULL) {
        fprintf(stderr, "Error: could not allocate pop_next.\n");
        exit(EXIT_FAILURE);
    }

    FILE *file = fopen("diagnostics.csv", "w");
    if (file == NULL) {
        perror("diagnostics.csv");
        exit(EXIT_FAILURE);
    }

    // Al tempo zero rho e u sono i campi appena letti dal file iniziale.
    diagnostic_t initial = measure(g, fields);
    write_measure(file, 0, initial, initial, rate);

    // I campi completi occupano più spazio delle diagnostiche. Li salviamo
    // con un intervallo indipendente, partendo dal campo iniziale.
    FILE *series = NULL;
    if (paraview_every > 0) {
        series = open_series();
        write_snapshot(series, 0, g, fields);
    }

    for (int step = 0; step < n_steps; step++) {
        one_step(lbm, fields, g, pop_next, omega, omega_c, step);

        // A questo punto tutti i siti sono stati aggiornati. Scambiamo i due
        // buffer: fields->pop contiene ora le popolazioni al tempo step + 1.
        swap(fields, &pop_next);

        // Dopo il primo passo il tempo è 1. Includiamo sempre l'ultimo istante.
        int t = step + 1;
        int need_diag = (t % print_every == 0 || t == n_steps);
        int need_paraview = (series != NULL && (t % paraview_every == 0 || t == n_steps));

        if (need_diag || need_paraview) {

            if (need_diag) {
                diagnostic_t current = measure(g, fields);
                write_measure(file, t, current, initial, rate);
            }
            if (need_paraview) {
                write_snapshot(series, t, g, fields);
            }
        }
    }

    if (series != NULL) close_series(series);
    free(pop_next);
    if (fclose(file) != 0) {
        perror("diagnostics.csv");
        exit(EXIT_FAILURE);
    }
}

