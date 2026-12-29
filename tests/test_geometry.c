#include <stdio.h>
#include <stdlib.h>
#include "geometry.h"


// Validazione periodic boundary condition (safe_mod)
static int check_safe_mod(const geometry_t *g) {
    // Ciclo su tutte le direzioni 
    for (int i = 0; i < g->D; i++) {

        const int N = g->N[i];
        // Ciclo su tutti i siti 
        for (int x = 0; x < N; x++) {

            // Check identità
            if (safe_mod(x, N, 0) != x) {
                fprintf(stderr, "Error: safe_mod does not satisfy the identity.\n");
                return EXIT_FAILURE;
            }
            // Ciclo sulle velocità 
            for (int c_i = -1; c_i <= 1; c_i++) {

                int x_new = safe_mod(x, N, c_i);

                // Check che rimane nel dominio
                if (x_new < 0 || x_new >= N) {
                    fprintf(stderr, "Error: safe_mod returns a coordinate outside the domain.\n");
                    return EXIT_FAILURE;
                }

                // Check se torna su se stesso
                if (safe_mod(x_new, N, -c_i) != x) {
                    fprintf(stderr, "Error: safe_mod does not satisfy reversibility.\n");
                    return EXIT_FAILURE;
                }

                // Check se torna il risultato atteso
                int expected = (x + N + c_i) % N;

                if (x_new != expected) {
                    fprintf(stderr, "Error: safe_mod returns the wrong coordinate.\n");
                    return EXIT_FAILURE;
                }

                // Check periodicità dopo N spostamenti
                int x_periodic = x;

                for (int j = 0; j < N; j++) {
                    x_periodic = safe_mod(x_periodic, N, c_i);
                }

                if (x_periodic != x) {
                    fprintf(stderr, "Error: safe_mod does not satisfy periodic boundary conditions.\n");
                    return EXIT_FAILURE;
                }
            }
        }
    }

    printf("Periodic boundary conditions validated.\n");

    return EXIT_SUCCESS;
}

//controllo che lexi e inverse_lexi siano corretti
static int check_lexi(const geometry_t *g, const int *x_test, int I_test){
    int x[g->D]; 
    inverse_lexi(g, I_test, x);
    for (int i = 0; i < g->D; i++) {
        if (x[i] != x_test[i]) {
            fprintf(stderr, "Error: inverse_lexi does not work.\n");
            return EXIT_FAILURE;
        }
    }
    
    int I = lexi(g, x_test);
    if (I != I_test) {
        fprintf(stderr, "Error: lexi does not work.\n");
        return EXIT_FAILURE;
    }

    for (int J = 0; J < g->N_tot; J++) {
        inverse_lexi(g, J, x);

        for (int k = 0; k < g->D; k++) {
            if (x[k] < 0 || x[k] >= g->N[k]) {
                fprintf(stderr, "Error: inverse_lexi returns values out of bound.\n");
                return EXIT_FAILURE;
            }
        }

        I = lexi(g, x);

        if (J != I) {
            fprintf(stderr, "Error: lexi(inverse_lexi(J))!= J.\n");
            return EXIT_FAILURE;
        }
    }

    printf("Lexicographic indexing successfully validated.\n");
    return EXIT_SUCCESS;
}


int main(void) {

    geometry_t g = {0};

    const int D = 2;
    const int N[] = {7, 11};
    const int N_tot = 77;
    const int x_test[] = {3, 5};
    const int I_test = 38;

    // Creazione della geometria
    create_geometry(&g, D);

    if (g.N == NULL || g.D != D) {
        fprintf(stderr, "Error: geometry has not been created correctly.\n");
        destroy_geometry(&g);
        return EXIT_FAILURE;
    }

    // Inizializzazione della geometria
    set_geometry(&g, N);

    if (g.D != D || g.N_tot != N_tot) {
        fprintf(stderr, "Error: geometry has not been initialized correctly.\n");
        destroy_geometry(&g);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < D; i++) {

        if (g.N[i] != N[i]) {
            fprintf(stderr, "Error: wrong number of sites in direction %d.\n", i);
            destroy_geometry(&g);
            return EXIT_FAILURE;
        }
    }

    printf("Geometry initialization validated.\n");

    // Verifica delle condizioni periodiche
    if (check_safe_mod(&g) != EXIT_SUCCESS) {
        destroy_geometry(&g);
        return EXIT_FAILURE;
    }

    //controllo funzionamento lexi e inverse_lexi
    if (check_lexi(&g, x_test, I_test) != EXIT_SUCCESS) {
        destroy_geometry(&g);
        return EXIT_FAILURE;
    }

    // Deallocazione e verifica dello stato finale
    destroy_geometry(&g);

    if (g.D != 0 || g.N_tot != 0 || g.N != NULL) {
        fprintf(stderr, "Error: geometry has not been reset correctly.\n");
        return EXIT_FAILURE;
    }

    printf("Geometry reset validated.\n");

    return EXIT_SUCCESS;
}
