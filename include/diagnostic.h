#ifndef DIAGNOSTIC_H
#define DIAGNOSTIC_H

#include <stdio.h>
#include "fields.h"

// Tutte le misure riferite allo stesso istante.
typedef struct {
    double mass;
    double energy;
    double ux_origin;
    double ux_max;
} diagnostic_t;

diagnostic_t measure(const geometry_t *g, const fields_t *fields);
double decay_rate(const geometry_t *g, const LBM_t *lbm);
void write_measure(FILE *file, int step, diagnostic_t d, diagnostic_t initial, double rate);

#endif
