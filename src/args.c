#include <errno.h>
#include <getopt.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <limits.h>

#include "args.h"

// Parse argument to long, needed since strtoi does not exist 
static bool parse_long(const char *s, long min, long max, long *out) {

    char *end;
    errno = 0;

    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || errno == ERANGE || v < min || v > max)
        return false;

    *out = v;
    return true;

}

// Parse argument to integer
static bool parse_int(const char *s, int min, int max, int *out) {
    long v;

    if (!parse_long(s, min, max, &v)) return false;
    *out = (int)v; 

    return true;
}

// Parse argument to real (double or float, see kkm.h)
static bool parse_real(const char *s, real *out) {
    char *end;
    errno = 0;

    double v = strtod(s, &end);
    if (end == s || *end != '\0' || errno == ERANGE || !isfinite((real)v))
        return false;
    
    *out = (real)v;
    return true;
}

static bool parse_str(const char *s, const char **out) {
    if (s[0] == '\0' || s[0] == '-') return false;
    *out = s;
    return true;
}

// Print to out file usage message
void args_usage(FILE *out, const char *prog) {
    fprintf(out, 
        "usage: %s -p FILE -l FILE -k N -o FILE [-g X] [-i N]\n\n"
            "-p, --input_points FILE    path to input points (.pts)\n"
            "-l, --input_labels FILE    path to input labels (.lbs)\n"
            "-k, --clusters N           number of cluster (>= 2)\n"
            "-g, --gamma X              value of gamma, used for rbf kernel (>0, default 1.0)\n"
            "-i, --max_iter N           number of max iterations (default 100)\n"
            "-o, --output FILE          labels are saved in this FILE\n"
            "-h, --help                 print this message\n"
            , prog);
}

static const real GAMMA = 1.0;
enum { MAX_ITER = 100};


// Parse the given arguments and saves them in a configuration struct
args_status_t args_parse(int argc, char **argv, config_t *cfg) {

    static const struct option opts[] = {
        {"input_points", required_argument, NULL, 'p'},
        {"input_labels", required_argument, NULL, 'l'},
        {"clusters", required_argument, NULL, 'k'},
        {"gamma", required_argument, NULL, 'g'},
        {"max_iter", required_argument, NULL, 'i'},
        {"output", required_argument, NULL, 'o'},
        {"help", no_argument, NULL, 'h'},
        {0}
    };

    *cfg = (config_t) {
        .max_iter = MAX_ITER, .gamma = GAMMA,
    };

    int c;

    while ((c = getopt_long(argc, argv, "p:l:k:g:i:o:h", opts, NULL)) != -1) {
        bool ok = true;

        const char *name = "";

        switch (c) {
            case 'p': name = "input_points"; ok = parse_str(optarg, &cfg->in_points); break;
            case 'l': name = "input_labels"; ok = parse_str(optarg, &cfg->in_labels); break;
            case 'k': name = "clusters"; ok = parse_int(optarg, 2, INT_MAX, &cfg->k); break;
            case 'g': name = "gamma"; ok = parse_real(optarg, &cfg->gamma) && cfg->gamma > 0; break;
            case 'i': name = "max_iter"; ok = parse_int(optarg, 1, INT_MAX, &cfg->max_iter); break;
            case 'o': name = "output"; ok = parse_str(optarg, &cfg->out); break;
            case 'h': return ARGS_HELP;
            default:  return ARGS_ERR;
        }

        if (!ok) {
            fprintf(stderr, "%s: --%s not valid: '%s'\n", argv[0], name, optarg);
            return ARGS_ERR;
        }
    }

    const char *err = NULL;

    if (optind < argc)
        err = "too many arguments";
    else if (!cfg->in_points)
        err = "input points file is required";
    else if (!cfg->in_labels)
        err = "input labels file is required";
    else if (!cfg->out) 
        err = "output file is required";
    else if (cfg->k == 0)
        err = "-k is required";

    if (err) {
        fprintf(stderr, "%s: %s\n", argv[0], err);
        return ARGS_ERR;
    }
    
    return ARGS_OK;
}