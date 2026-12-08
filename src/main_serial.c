#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "kkm.h"
#include "kkm_io.h"
#include "args.h"


int main(int argc, char *argv[]) {

    // Initialize state and constants pointers

    kkm_constants_t constants = {0};

    kkm_state_t state = {0};

    // Parsing arguments

    config_t config = {0};
    
    args_status_t status = args_parse(argc, argv, &config);

    if (status == ARGS_HELP) {
        args_usage(stdout, argv[0]);
        return EXIT_SUCCESS;
    } else if (status == ARGS_ERR) {
        args_usage(stderr, argv[0]);
        return EXIT_FAILURE;
    }

    constants.k = config.k;


    // Load data

    int32_t d;
    double *X = NULL; // data points

    

    io_status_t io_status;
    
    io_status = read_points(config.in_points, &constants.n, &d, &X);

    if (io_status != IO_OK) {
        fprintf(stderr, "Error reading points file: %s\n", io_status_string(io_status));
        return EXIT_FAILURE;
    }

    constants.n_loc = constants.n;
    constants.r_0 = 0;

    // Load labels

    io_status = read_labels(config.in_labels, constants.n, config.k, &state.labels);

    if (io_status != IO_OK) {
        fprintf(stderr, "Error reading labels file: %s\n", io_status_string(io_status));
        goto cleanup;
    }

    // Allocate P and K

    
    // Compute K 


    // Free X

    // Allocate other state variables

    state.sizes = malloc((size_t)constants.k * sizeof(int32_t));
    if (state.sizes == NULL) {
        fprintf(stderr, "sizes: cannot allocate %zu bytes\n", (size_t)constants.k * sizeof(int32_t));
        goto cleanup;
    }

    state.E = malloc((size_t)constants.n_loc * constants.k * sizeof(real));
    if (state.E == NULL) {
        fprintf(stderr, "E: cannot allocate %zu bytes\n", (size_t)constants.n_loc * constants.k * sizeof(*state.E));
        goto cleanup;
    }

    state.C = malloc((size_t)constants.k * sizeof(real));
    if (state.C == NULL) {
        fprintf(stderr, "C: cannot allocate %zu bytes\n", (size_t)constants.k * sizeof(real));
        goto cleanup;
    }

    // Cycles 


    // Write output labels

    // Free rest 

cleanup:
    return EXIT_FAILURE;
}