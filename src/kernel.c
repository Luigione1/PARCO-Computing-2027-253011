#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#include "kernel.h"

static const char *const kernel_types[KERNEL_COUNT] = {
    [KERNEL_LINEAR] = "linear",
    [KERNEL_POLY] = "poly",
    [KERNEL_RBF] = "rbf",
};

static inline real ipow (real base, int32_t degree) {

    real power = base;

    for (int32_t i = 0; i < degree - 1; ++i) {
        power *= base;
    }

    return power;
}

static inline real scalar_prod (const double *xi, const double *xj, int32_t d) {

    real sum = 0;

    for (int32_t i = 0; i < d; ++i) {
        sum += xi[i] * xj[i];
    }

    return sum;

}

static inline real sq_dist (const double *xi, const double *xj, int32_t d) {

    real sum = 0.0;
    real diff = 0.0;

    for (int32_t i = 0; i < d; ++i) {

        diff = xi[i] - xj[i];

        sum += diff * diff;
    }

    return sum;

}


void compute_K (kkm_constants_t *cst, const double *X, int32_t d, const kernel_args_t *ker_args) {

    const double *xi = NULL;
    const double *xj = NULL;
    real base = 0.0;

    switch (ker_args->type){

        case KERNEL_LINEAR:

            for (int32_t i = 0; i < cst->n_loc; ++i) {

                xi = X + (size_t)(cst->r_0 + i) * d;

                for (int32_t j = 0; j < cst->n; ++j) {

                    xj = X + (size_t)j * d;

                    cst->K[(size_t)i * cst->n + j] = scalar_prod(xi, xj , d);
                }

                cst->P[(size_t)i] = cst->K[(size_t)i * cst->n + cst->r_0 + i];
            }

        break;

        case KERNEL_POLY:


            for (int32_t i = 0; i < cst->n_loc; ++i) {

                xi = X + (size_t)(cst->r_0 + i) * d;

                for (int32_t j = 0; j < cst->n; ++j) {

                    xj = X + (size_t)j * d;

                    base = ker_args->gamma * scalar_prod(xi, xj , d) + ker_args->coef0;

                    cst->K[(size_t)i * cst->n + j] = ipow(base, ker_args->degree);
                }

                cst->P[(size_t)i] = cst->K[(size_t)i * cst->n + cst->r_0 + i];
            }

        break;

        case KERNEL_RBF:

            for (int32_t i = 0; i < cst->n_loc; ++i) {

                xi = X + (size_t)(cst->r_0 + i) * d;

                for (int32_t j = 0; j < cst->n; ++j) {

                    xj = X + (size_t)j * d;
                    
                    cst->K[(size_t)i * cst->n + j] = exp(-ker_args->gamma * sq_dist(xi, xj, d));

                }

                cst->P[(size_t)i] = cst->K[(size_t)i * cst->n + cst->r_0 + i];
            }

        break;

        default:
            fprintf(stderr, "Unknown kernel type, aborting\n");
            abort();
        break;
    }
    
}

bool string_to_kernel (const char *name, kernel_type_t *kernel) {

    for (int i = 0; i < KERNEL_COUNT; ++i) {
        if (strcmp(name, kernel_types[i]) == 0) {
            *kernel = i;
            return true;
        }
    }

    return false;

}

const char *kernel_to_string (kernel_type_t kernel) {

    if ((unsigned)kernel >= KERNEL_COUNT) {
        return "unknown";
    }

    return kernel_types[kernel];

}