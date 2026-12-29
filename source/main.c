// Su Linux rende disponibile clock_gettime anche con -std=c11.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "initialization.h"
#include "simulation.h"

// Misuriamo il tempo reale trascorso. Conta la differenza tra due letture.
// L'orologio monotono non risente delle correzioni dell'ora di sistema.
static double seconds_now(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return t.tv_sec + t.tv_nsec * 1.0e-9;
}

// Usiamo il tempo della sola evoluzione per confrontare reticoli diversi.
// Un aggiornamento comprende tutte le Q direzioni di un sito per un passo.
static void report_times(const parameters_t *p, int sites,
                         double init, double evolution, double total) {
    if (evolution <= 0.0) {
        fprintf(stderr, "Run troppo breve per misurare la velocita. Aumenta n_steps.\n");
        return;
    }
    double ms_per_step = 1000.0 * evolution / p->n_steps;
    double steps_per_second = p->n_steps / evolution;
    double mlups = sites * steps_per_second / 1.0e6;

    printf("\nD%dQ%d | %d siti | %d passi\n", p->D, p->Q, sites, p->n_steps);
    printf("Inizializzazione     %12.6f s\n", init);
    printf("Evoluzione           %12.6f s\n", evolution);
    printf("Tempo totale         %12.6f s\n", total);
    printf("Tempo medio per passo%12.6f ms\n", ms_per_step);
    printf("Passi al secondo     %12.3f\n", steps_per_second);
    printf("Prestazioni          %12.3f MLUPS\n", mlups);

    // La modalita 'a' mantiene le misure delle esecuzioni precedenti.
    FILE *file = fopen("tempi.csv", "a");
    if (file == NULL) {
        perror("tempi.csv");
        exit(EXIT_FAILURE);
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        perror("tempi.csv");
        exit(EXIT_FAILURE);
    }
    if (ftell(file) == 0) {
        fprintf(file, "D,Q,N_x,N_y,N_z,tau,rho0,U0,n_steps,print_every,"
                      "init_s,evolution_s,total_s,ms_per_step,steps_per_s,MLUPS\n");
    }

    // Le direzioni assenti hanno lunghezza 1 per il calcolo del numero di siti.
    int ny = p->D >= 2 ? p->N[1] : 1;
    int nz = p->D == 3 ? p->N[2] : 1;
    fprintf(file, "%d,%d,%d,%d,%d,%.17g,%.17g,%.17g,%d,%d,"
                  "%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            p->D, p->Q, p->N[0], ny, nz, p->tau, p->rho0, p->U0,
            p->n_steps, p->print_every, init, evolution, total,
            ms_per_step, steps_per_second, mlups);
    if (ferror(file) || fclose(file) != 0) {
        perror("tempi.csv");
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    // 1. Il tempo totale parte prima della lettura della tabella.
    double start = seconds_now();
    parameters_t p = read_parameters();

    // 2. Creiamo il modello e il reticolo. La lettera D stabilisce quante
    //    delle tre lunghezze salvate in p.N dobbiamo usare.
    LBM_t lbm = {0};
    geometry_t g = {0};
    fields_t fields = {0};

    create_LBM(p.D, p.Q, p.tau, &lbm);
    create_geometry(&g, p.D);
    set_geometry(&g, p.N);
    create_fields(&g, &lbm, &fields);
    int sites = g.N_tot;  // destroy_geometry azzera anche N_tot.

    // 3. Salviamo rho e u iniziali e li rileggiamo nel formato usato in memoria.
    write_initial_fields(&g, p.rho0, p.U0);
    read_initial_fields(&g, &fields);

    // 4. Ora conosciamo rho e u. Da questi ricaviamo le Q popolazioni per sito.
    initialize_pop_eq(&g, &lbm, &fields);

    // 5. Cronometriamo l'intera evoluzione, inclusi i salvataggi CSV e ParaView.
    double before = seconds_now();
    time_evolution(&lbm, &fields, &g, p.n_steps, p.print_every, p.paraview_every);
    double after = seconds_now();

    // 6. Il tempo totale include anche il rilascio della memoria.
    destroy_fields(&fields);
    destroy_geometry(&g);
    destroy_LBM(&lbm);
    double end = seconds_now();

    if (p.paraview_every > 0) {
        printf("ParaView: paraview/campi.pvd (intervallo %d passi)\n", p.paraview_every);
    }
    report_times(&p, sites, before - start, after - before, end - start);
    return EXIT_SUCCESS;
}
