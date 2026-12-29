#ifndef INITIALIZATION_H
#define INITIALIZATION_H

#include "fields.h"

// Una variabile per ogni riga di input/parameters.in.
// N contiene le tre lunghezze. La geometria ne usa solo le prime D.
typedef struct {
    int D, Q;
    int N[3];
    double tau, rho0, U0;
    int n_steps, print_every, paraview_every;
} parameters_t;

parameters_t read_parameters(void);
void write_initial_fields(const geometry_t *g, double rho0, double U0);
void read_initial_fields(const geometry_t *g, fields_t *fields);

#endif
