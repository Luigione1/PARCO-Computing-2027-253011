#ifndef KERNEL_H
#define KERNEL_H

#include <stdbool.h>

#include "kkm.h"

typedef enum {
    KERNEL_LINEAR,
    KERNEL_POLY,
    KERNEL_RBF,
    KERNEL_COUNT
} kernel_type_t;

typedef struct kernel_args_t {

    kernel_type_t type;
    real gamma;
    real coef0;
    int32_t degree;

} kernel_args_t;

/* Build the local rows of K (once).
 *   in : X (n x d, all points), d, cst->n, n_loc, r_0, type, gamma, coef0, degree
 *   out: cst->K, cst->P (diag(K)) 
 * Both K and P are allocated by the caller */
void compute_K (kkm_constants_t *cst, const double *X, int32_t d, const kernel_args_t *ker_args);

/* Writes the kernel type based on the string and returns a boolean
 * returns true on success, false on invalid string (kernel is not touched) */ 
bool string_to_kernel (const char *name, kernel_type_t *kernel);

/* Writes the string corresponding to the kernel type
 * returns 'unknown' if the kernel_type does not exist */ 
const char *kernel_to_string (kernel_type_t kernel);


#endif