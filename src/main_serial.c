#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <inttypes.h>  

#include "args.h"
#include "kernel.h"
#include "kkm.h"
#include "kkm_io.h"
#include "kkm_utils.h"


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

    if (config.k > constants.n) {
        fprintf(stderr, "Number of clusters (%d) exceeds number of points (%" PRId32 ")\n", config.k, constants.n);
        ret = EXIT_FAILURE;
        goto cleanup;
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

    compute_K (&constants, X, d, &config.kernel_args);

    // Free X
    
    free(X);
    X = NULL;

    // Cycles 

    real obj_ret = 0;
    real prev_obj_ret = INFINITY;
    int32_t labels_changed;
    int iter;

    compute_sizes (&constants, &state);

    for (iter = 0; iter < config.max_iter; ++iter) {

        compute_E (&constants, &state);

        compute_C (&constants, &state);

        obj_ret = objective (&constants, &state);

        if (!(obj_ret <= prev_obj_ret * (1 + 1e-12))) {
            fprintf(stderr, "monotone objective failed at iteration %d, values : current: %.17f , previous %.17f\n", iter, obj_ret, prev_obj_ret);
        }

        prev_obj_ret = obj_ret;

        labels_changed = argmin (&constants, &state); 

        compute_sizes (&constants, &state);


        fprintf(stdout, "iter: %d, objective: %.17f, labels_changed: %"PRId32"\n", iter, obj_ret, labels_changed);

        if (labels_changed == 0) {
            break;
        } 

    }

    if (iter == config.max_iter) {
        fprintf(stdout, "kkm did not converge and stopped at max iterations (%d) with objective: %.17f\n", config.max_iter, obj_ret);
    } else {
        fprintf(stdout, "kkm converged after %d iteraions\n", iter);
    }

    // Write output labels

    io_status = write_labels(config.out, constants.n, state.labels);

    if (io_status != IO_OK) {
        fprintf(stderr, "Error writing labels file: %s\n", io_status_string(io_status));
        ret = EXIT_FAILURE;
        goto cleanup;
    }

    // Free rest and return

    ret = EXIT_SUCCESS;

cleanup:

    free(X);
    X = NULL;
    kkm_free(&constants, &state);

    return ret;

}