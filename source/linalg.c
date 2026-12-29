#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "linalg.h"

double dot(double const *x, double const *y, int n){

    if (x == NULL || y == NULL) {
        fprintf(stderr, "Error: input vectors must not be NULL.\n");
        exit(EXIT_FAILURE);
    }

    if (n <= 0) {
        fprintf(stderr, "Error: vector dimension must be positive.\n");
        exit(EXIT_FAILURE);
    }
	double sum = 0;
	for(int i = 0; i < n; i++){
		sum += x[i] * y[i];
	}

	return sum;
}

double norm(double const *x, int n){
    //non serve ripetere i controllo perchè sono già in dot
    return sqrt(dot(x, x, n));
}

double norm_squared(double const *x, int n){
    //non serve ripetere i controllo perchè sono già in dot
    return dot(x, x, n);
}

void copy_vec(double const *x, double *y, int n){
	
    if (x == NULL || y == NULL) {
        fprintf(stderr, "Error: input vectors must not be NULL.\n");
        exit(EXIT_FAILURE);
    }

    if (n <= 0) {
        fprintf(stderr, "Error: vector dimension must be positive.\n");
        exit(EXIT_FAILURE);
    }	
	
    for (int i = 0; i < n; i++){
		y[i] = x[i];
	}

}

void axpy(double const *x, double *y, double const alpha, int n){
	
    if (x == NULL || y == NULL) {
        fprintf(stderr, "Error: input vectors must not be NULL.\n");
        exit(EXIT_FAILURE);
    }

    if (n <= 0) {
        fprintf(stderr, "Error: vector dimension must be positive.\n");
        exit(EXIT_FAILURE);
    }
	
    for (int i = 0; i<n; i++){

		y[i] += alpha * x[i];
		
	}

}
