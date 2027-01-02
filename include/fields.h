#ifndef FIELDS_H
#define FIELDS_H

#include "LBM.h"
#include "geometry.h"

typedef struct {
	double *rho; //densità, rho[I]
	double *u; //velocità media macroscopica, u[k*N_tot + I]
    double *pop; //buffer per popolazione al tempo t, pop[q*N_tot + I]
}fields_t;

void create_fields(const geometry_t *g, const LBM_t *lbm, fields_t *fields);
void destroy_fields(fields_t *fields);
void macroscopic_fields(fields_t *fields, const geometry_t *g, const LBM_t *lbm, int I); 
void swap(fields_t *fields, double **pop_next);

#endif 
