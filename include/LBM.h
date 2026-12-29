#ifndef LBM_H
#define LBM_H 

#define CS2 (1.0 / 3.0) //definizione della costante c_s2

//lavoriamo in lattice units quindi delta_x = delta_t = 1

typedef struct {
    int D;          // Numero di dimensioni
    int Q;	  // Numero di Velocità
    const int *c;	  // Velocità fisse c_i
    const double *w;	  // Pesi fissi w_i
    double tau;     // tau per calcolare la viscosità cinematica
    double nu;
}LBM_t;

double equilibrium(const double rho_I, const double w_q, const double cu, const double u2);
void create_LBM(int D, int Q, double tau, LBM_t *lbm); // creazione della struttura LBM
void destroy_LBM(LBM_t *lbm); //distruzione della struttura LBM
double op_BGK(const double f_eqJ, double const f_popJ, const double omega); //definizione dell'operatore BGK

#endif
