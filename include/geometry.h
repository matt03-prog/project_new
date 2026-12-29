#ifndef GEOMETRY_H
#define GEOMETRY_H

typedef struct {
    int D;       // Dimensione dello spazio
    int *N;      // Vettore di D elementi con il numero di siti per direzione
    int N_tot;   // Numero totale di siti
} geometry_t;

void create_geometry(geometry_t *g, int D);
void set_geometry(geometry_t *g, const int *N);
void destroy_geometry(geometry_t *g);
int safe_mod(int x, int N, int c_i);
int lexi(const geometry_t *g, const int *x);
void inverse_lexi(const geometry_t *g, int index, int *x_new);

#endif
