#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "kkm.h"
#include "kkm_io.h"
#include "args.h"


int main(int argc, char *argv[]) {

    // Parsing arguments

    config_t config;
    args_status_t status = args_parse(argc, argv, &config);

    if (status == ARGS_HELP) {

        args_usage(stdout, argv[0]);
        return EXIT_SUCCESS;

    } else if (status == ARGS_ERR) {

        args_usage(stderr, argv[0]);
        return EXIT_FAILURE;
    }


}