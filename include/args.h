#ifndef ARGS_H
#define ARGS_H

#include <stdio.h>

#include "kkm.h"
#include "kernel.h"

// Configuration for a given run of the program, parsed from command line arguments
typedef struct {

    const char *in_points;
    const char *in_labels;
    int k;
    kernel_args_t kernel_args;
    int max_iter;
    const char *out;

} config_t;

typedef enum { ARGS_OK, ARGS_HELP, ARGS_ERR } args_status_t;

/*
 * Parse command line arguments and populate the configuration struct.
 */
args_status_t args_parse(int argc, char **argv, config_t *cfg);

/*
 * Print usage message to the specified file.
 */
void args_usage(FILE *out, const char *prog);

#endif 
