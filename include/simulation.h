#ifndef SIMULATION_H
#define SIMULATION_H

#include "geometry.h"
#include "fields.h"
#include "LBM.h"

void initialize_pop_eq(const geometry_t *g, const LBM_t *lbm, fields_t *fields);

void stream_coll(const LBM_t *lbm, const fields_t *fields, const geometry_t *g,
                 int I, double *pop_next, double omega, double omega_c, double u2, int coord[3]);

void one_step(const LBM_t *lbm, fields_t *fields, const geometry_t *g, double *pop_next, double omega, double omega_c, int step);

void time_evolution(const LBM_t *lbm, fields_t *fields, const geometry_t *g,
                    int n_steps, int print_every, int paraview_every);

#endif
