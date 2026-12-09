#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "kkm.h"
#include "kkm_io.h"
#include "kkm_utils.h"
#include "args.h"


int main(int argc, char *argv[]) {

    // Initialize state and constants pointers

    int ret = EXIT_FAILURE;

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


    // Reading points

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

    // Allocate constants and state variables

    if (kkm_alloc(&constants, &state) != 0) {
        fprintf(stderr, "Error allocating kkm constants and state variables\n");
        ret = EXIT_FAILURE;
        goto cleanup;
    }

    // Load labels

    io_status = read_labels(config.in_labels, constants.n, config.k, state.labels);

    if (io_status != IO_OK) {
        fprintf(stderr, "Error reading labels file: %s\n", io_status_string(io_status));
        ret = EXIT_FAILURE;
        goto cleanup;
    }
    
    // Compute K 

    // Free X
    
    free(X);
    X = NULL;

    // Cycles 

    // Write output labels

    io_status = write_labels(config.out, constants.n, state.labels);

    // Free rest 


    ret = EXIT_SUCCESS;

cleanup:

    free(X);
    X = NULL;
    kkm_free(&constants, &state);

    return ret;

}