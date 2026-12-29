#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include "initialization.h"

// Leggiamo una riga alla volta. Il testo dopo # serve solo a chi legge la tabella.
static double read_value(FILE *file, const char *name) {
    char line[256], label[32], extra;
    double value;

    if (fgets(line, sizeof line, file) == NULL) {
        fprintf(stderr, "Error: missing parameter %s.\n", name);
        exit(EXIT_FAILURE);
    }

    // Togliamo il commento. Se resta un terzo dato, la riga non è valida.
    line[strcspn(line, "#")] = '\0';
    int count = sscanf(line, "%31s %lf %c", label, &value, &extra);
    if (count != 2 || strcmp(label, name) != 0 || !isfinite(value)) {
        fprintf(stderr, "Error: check the row for %s in parameters.in.\n", name);
        exit(EXIT_FAILURE);
    }
    return value;
}

// Evitiamo ad esempio di convertire per errore 2.5 dimensioni in 2.
static int read_integer(FILE *file, const char *name) {
    double value = read_value(file, name);
    if (value < 1 || value > INT_MAX || value != floor(value)) {
        fprintf(stderr, "Error: %s must be a positive integer.\n", name);
        exit(EXIT_FAILURE);
    }
    return (int)value;
}

parameters_t read_parameters(void) {
    FILE *file = fopen("input/parameters.in", "r");
    if (file == NULL) {
        perror("input/parameters.in");
        exit(EXIT_FAILURE);
    }

    // Saltiamo il titolo e leggiamo i valori nello stesso ordine della tabella.
    char title[256];
    if (fgets(title, sizeof title, file) == NULL) {
        fprintf(stderr, "Error: empty parameters.in.\n");
        exit(EXIT_FAILURE);
    }

    parameters_t p;
    p.D           = read_integer(file, "D");
    p.Q           = read_integer(file, "Q");
    p.N[0]        = read_integer(file, "N_x");
    p.N[1]        = read_integer(file, "N_y");
    p.N[2]        = read_integer(file, "N_z");
    p.tau         = read_value(file, "tau");
    p.rho0        = read_value(file, "rho0");
    p.U0          = read_value(file, "U0");
    p.n_steps     = read_integer(file, "n_steps");
    p.print_every = read_integer(file, "print_every");

    // Con le vecchie tabelle, prive della riga finale, i risultati restano solo in CSV.
    p.paraview_every = 0;
    // Consumiamo eventuali spazi e righe vuote alla fine della tabella.
    fscanf(file, " ");
    if (!feof(file)) {
        double interval = read_value(file, "paraview_every");
        if (interval < 0 || interval > INT_MAX || interval != floor(interval)) {
            fprintf(stderr, "Error: paraview_every must be a non-negative integer.\n");
            exit(EXIT_FAILURE);
        }
        p.paraview_every = (int)interval;
    }
    fclose(file);

    if (p.D > 3 || p.rho0 <= 0) {
        fprintf(stderr, "Error: D must be 1, 2 or 3 and rho0 must be positive.\n");
        exit(EXIT_FAILURE);
    }
    // create_LBM controlla già la coppia (D,Q) e il valore di tau.
    return p;
}

// Scriviamo una riga per sito, con rho seguita dalle D componenti della velocità.
void write_initial_fields(const geometry_t *g, double rho0, double U0) {
    FILE *file = fopen("fields_init.in", "w");
    if (file == NULL) {
        perror("fields_init.in");
        exit(EXIT_FAILURE);
    }

    const double pi = acos(-1.0);
    double kx = 2.0 * pi / g->N[0];
    double ky = 0.0;
    if (g->D >= 2) ky = 2.0 * pi / g->N[1];

    for (int I = 0; I < g->N_tot; I++) {
        int x[3] = {0};
        double u[3] = {0.0};
        inverse_lexi(g, I, x);

        // Su un quadrato kx/ky = 1. Sul rettangolo il fattore mantiene div u = 0.
        // In 3D ogni piano parte dallo stesso campo e u_z resta inizialmente zero.
        if (g->D >= 2) {
            u[0] =  U0 * cos(kx * x[0]) * sin(ky * x[1]);
            u[1] = -U0 * (kx / ky) * sin(kx * x[0]) * cos(ky * x[1]);
        } else {
            // In una dimensione c'è solo la componente x.
            u[0] = U0;
        }

        fprintf(file, "%.17g", rho0);
        for (int k = 0; k < g->D; k++) fprintf(file, " %.17g", u[k]);
        fprintf(file, "\n");
    }
    if (ferror(file) || fclose(file) != 0) {
        fprintf(stderr, "Error: could not write fields_init.in.\n");
        exit(EXIT_FAILURE);
    }
}

// Il file contiene un sito per riga. In memoria teniamo vicini tutti i valori
// di u_x, poi quelli di u_y e infine, quando D = 3, quelli di u_z.
void read_initial_fields(const geometry_t *g, fields_t *fields) {
    FILE *file = fopen("fields_init.in", "r");
    if (file == NULL) {
        perror("fields_init.in");
        exit(EXIT_FAILURE);
    }

    for (int I = 0; I < g->N_tot; I++) {
        if (fscanf(file, "%lf", &fields->rho[I]) != 1 || fields->rho[I] <= 0) {
            fprintf(stderr, "Error: check initial density at site %d.\n", I);
            exit(EXIT_FAILURE);
        }

        for (int k = 0; k < g->D; k++) {
            size_t j = (size_t)k * g->N_tot + I;
            if (fscanf(file, "%lf", &fields->u[j]) != 1 || !isfinite(fields->u[j])) {
                fprintf(stderr, "Error: check velocity at site %d.\n", I);
                exit(EXIT_FAILURE);
            }
        }
    }
    fclose(file);
}
