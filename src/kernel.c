#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "kernel.h"

static const char *const kernel_types[KERNEL_COUNT] = {
    [KERNEL_LINEAR] = "linear",
    [KERNEL_POLY] = "poly",
    [KERNEL_RBF] = "rbf",
};

void compute_K (kkm_constants_t *cst, const double *X, int32_t d, const kernel_args_t *ker_args) {

}

bool string_to_kernel (const char *name, kernel_type_t *kernel) {

    assert (name != NULL);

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