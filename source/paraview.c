#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "paraview.h"

// Un errore di scrittura può comparire anche alla chiusura del file.
static void finish_file(FILE *file, const char *path) {
    int failed = ferror(file);
    if (fclose(file) != 0 || failed) {
        fprintf(stderr, "Error: could not write %s.\n", path);
        exit(EXIT_FAILURE);
    }
}

FILE *open_series(void) {
    // La cartella nasce nella directory della run, anche sotto SLURM.
    if (mkdir("paraview", 0755) != 0 && errno != EEXIST) {
        perror("paraview");
        exit(EXIT_FAILURE);
    }

    FILE *series = fopen("paraview/campi.pvd", "w");
    if (series == NULL) {
        perror("paraview/campi.pvd");
        exit(EXIT_FAILURE);
    }
    fprintf(series, "<?xml version=\"1.0\"?>\n"
                    "<VTKFile type=\"Collection\" version=\"0.1\" byte_order=\"LittleEndian\">\n"
                    "  <Collection>\n");
    return series;
}

// VTK descrive il reticolo con gli indici estremi inclusi.
// Per esempio, un reticolo 128 x 128 occupa x e y da 0 a 127 e il solo piano z = 0.
static void write_grid(FILE *file, const geometry_t *g) {
    int xmax = g->N[0] - 1;
    int ymax = g->D >= 2 ? g->N[1] - 1 : 0;
    int zmax = g->D == 3 ? g->N[2] - 1 : 0;

    fprintf(file, "<?xml version=\"1.0\"?>\n"
                  "<VTKFile type=\"ImageData\" version=\"0.1\" byte_order=\"LittleEndian\">\n"
                  "  <ImageData WholeExtent=\"0 %d 0 %d 0 %d\" Origin=\"0 0 0\" Spacing=\"1 1 1\">\n"
                  "    <Piece Extent=\"0 %d 0 %d 0 %d\">\n"
                  "      <PointData Scalars=\"rho\" Vectors=\"u\">\n",
            xmax, ymax, zmax, xmax, ymax, zmax);
}

static void write_fields(FILE *file, const geometry_t *g, const fields_t *fields) {
    // Con lexi la x varia più rapidamente di y e z, come nel formato VTK.
    fprintf(file, "<DataArray type=\"Float64\" Name=\"rho\" format=\"ascii\">\n");
    for (int I = 0; I < g->N_tot; I++) {
        fprintf(file, "%.17g\n", fields->rho[I]);
    }
    fprintf(file, "</DataArray>\n");

    // Il codice conserva le componenti in blocchi separati. In ogni riga
    // del file riuniamo ux, uy, uz di un sito. Le componenti assenti valgono 0.
    fprintf(file, "<DataArray type=\"Float64\" Name=\"u\" NumberOfComponents=\"3\" format=\"ascii\">\n");
    for (int I = 0; I < g->N_tot; I++) {
        double u[3] = {0.0};
        for (int k = 0; k < g->D; k++) {
            u[k] = fields->u[(size_t)k * g->N_tot + I];
        }
        fprintf(file, "%.17g %.17g %.17g\n", u[0], u[1], u[2]);
    }
    fprintf(file, "</DataArray>\n");
}

void write_snapshot(FILE *series, int step, const geometry_t *g, const fields_t *fields) {
    char path[64];
    snprintf(path, sizeof path, "paraview/campi_%08d.vti", step);
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    write_grid(file, g);
    write_fields(file, g, fields);
    fprintf(file, "      </PointData>\n      <CellData/>\n"
                  "    </Piece>\n  </ImageData>\n</VTKFile>\n");
    finish_file(file, path);

    // Delta t = 1. Salviamo il passo effettivo, anche se l'ultimo intervallo è più corto.
    // Il percorso relativo permette di spostare insieme i file dal cluster al Mac.
    fprintf(series, "    <DataSet timestep=\"%d\" group=\"\" part=\"0\" file=\"campi_%08d.vti\"/>\n",
            step, step);
}

void close_series(FILE *series) {
    fprintf(series, "  </Collection>\n</VTKFile>\n");
    finish_file(series, "paraview/campi.pvd");
}
