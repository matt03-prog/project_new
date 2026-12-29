#ifndef PARAVIEW_H
#define PARAVIEW_H

#include <stdio.h>
#include "fields.h"

// Il file .pvd elenca i tempi e rimanda a un file .vti per ogni istante.
FILE *open_series(void);
void write_snapshot(FILE *series, int step, const geometry_t *g, const fields_t *fields);
void close_series(FILE *series);

#endif
