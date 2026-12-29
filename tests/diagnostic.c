#include <math.h>
#include <stdlib.h>
#include "diagnostic.h"

diagnostic_t measure(const geometry_t *g, const fields_t *fields) {
    // All'inizio di ogni misura ripartiamo da zero per massa ed energia.
    diagnostic_t d = {0};

    // Il sito all'origine ha I = 0. Usiamo il primo valore come primo massimo,
    // così il confronto è valido anche se tutte le velocità sono negative.
    d.ux_origin = fields->u[0];
    d.ux_max = d.ux_origin;

    for (int I = 0; I < g->N_tot; I++) {
        double rho = fields->rho[I];
        double u2 = 0.0;

        for (int k = 0; k < g->D; k++) {
            double uk = fields->u[(size_t)k * g->N_tot + I];
            u2 += uk * uk;
        }

        d.mass += rho;
        d.energy += 0.5 * rho * u2;

        // u_x occupa il primo blocco di N_tot elementi di fields->u.
        if (fields->u[I] > d.ux_max) d.ux_max = fields->u[I];
    }
    return d;
}

// Per il campo del nostro esercizio u(t) = u(0) exp(-rate * t).
// Quando i due lati sono uguali si ritrova rate = 2 * nu * k^2.
double decay_rate(const geometry_t *g, const LBM_t *lbm) {
    if (g->D == 1) return 0.0;      // La velocità iniziale è costante.
    if (lbm->Q == 5) return NAN;    // Il confronto idrodinamico qui non si applica.

    double pi = acos(-1.0);
    double kx = 2.0 * pi / g->N[0];
    double ky = 2.0 * pi / g->N[1];
    return lbm->nu * (kx * kx + ky * ky);
}

void write_measure(FILE *file, int step, diagnostic_t d, diagnostic_t initial, double rate) {
    // Il denominatore resta la massa al tempo zero per tutta la simulazione.
    double error = 100.0 * fabs(d.mass - initial.mass) / initial.mass;
    double factor = exp(-rate * step);
    double ux_origin_exact = initial.ux_origin * factor;
    double ux_max_exact = initial.ux_max * factor;

    if (step == 0) {
        fprintf(file, "step,mass,error_percent,energy,ux_origin,ux_origin_exact,ux_max,ux_max_exact\n");
    }

    // Le 17 cifre significative preservano anche gli scarti piccoli sulla massa.
    fprintf(file, "%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
            step, d.mass, error, d.energy, d.ux_origin, ux_origin_exact, d.ux_max, ux_max_exact);

    if (ferror(file)) {
        fprintf(stderr, "Error: could not write diagnostics.csv.\n");
        exit(EXIT_FAILURE);
    }
}
