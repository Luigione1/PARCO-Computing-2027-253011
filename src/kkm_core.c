#include <stdlib.h>
#include <math.h>

#include "kkm.h"

/* D(i, c) = P_i - 2 E_ic + C_c, one value at a time (D is never stored).
 *   in : P, E, C, k, local row i, cluster c
 *   ret: D(i, c) */
static inline real dist(const real *P, const real *E, const real *C, int32_t k, int32_t i, int32_t c){

    return P[i] - 2 * E[(size_t)i * k + c] + C[c];

}


void compute_E (const kkm_constants_t *cst, kkm_state_t *st) {

    for (int32_t i = 0; i < cst->n_loc; ++i) {
        for (int32_t j = 0; j < cst->k; ++j) {
            st->E[(size_t)i * cst->k + j] = 0;
        }
    }

    for (int32_t i = 0; i < cst->n_loc; ++i) {


        for (int32_t j = 0; j < cst->n; ++j) {

            int32_t label = st->labels[j];

            real value =cst->K[(size_t)i * cst->n + j];

            st->E[(size_t)i * cst->k + label] += value;

        }

        for (int32_t c = 0; c < cst->k; ++c) {

            if (st->sizes[c] == 0) continue;  // Division by zero

            st->E[(size_t)i * cst->k + c] /= st->sizes[c];
        }
        
    }

}

void compute_C (const kkm_constants_t *cst, kkm_state_t *st) {

    for (int32_t c = 0; c < cst->k; ++c) {
        st->C[(size_t)c] = 0;
    }


    for (int32_t i = 0; i < cst->n_loc; ++i) {

        int32_t label = st->labels[cst->r_0 + i];

        st->C[(size_t)label] += st->E[(size_t)i * cst->k + label];

    }

    for (int32_t c = 0; c < cst->k; ++c) {

        if (st->sizes[c] == 0) continue;  // Division by zero

        st->C[(size_t)c] /= st->sizes[c];
    }
}

real objective (const kkm_constants_t *cst, const kkm_state_t *st) {

    real J = 0;

    for (int32_t i = 0; i < cst->n_loc; ++i) {

        J += dist(cst->P, st->E, st->C, cst->k, i, st->labels[cst->r_0 + i]);

    }

    return J;

}

int32_t argmin (const kkm_constants_t *cst, kkm_state_t *st) {
        
    int32_t labels_changed = 0;

    for (int32_t i = 0; i < cst->n_loc; ++i) {

        real dist_curr = 0.0;
        real dist_min = INFINITY;
        int32_t prev_label = st->labels[cst->r_0 + i];
        int32_t best_label = prev_label;

        for (int32_t j = 0; j < cst->k; ++j) {

            dist_curr = dist(cst->P, st->E, st->C, cst->k, i, j);

            if (dist_curr < dist_min){
                dist_min = dist_curr;
                best_label = j;
            }

        }

        if (prev_label != best_label) {
            st->labels[cst->r_0 + i] = best_label;
            ++labels_changed;
        }

    }

    return labels_changed;

}

void compute_sizes(const kkm_constants_t *cst, kkm_state_t *st) {

    // Re-initialize sizes
    for (int32_t i = 0; i < cst->k; i++) {
        st->sizes[i] = 0;
    }
 
    int32_t cluster = 0;

    // Calculate new sizes
    for (int32_t i = 0; i < cst->n; ++i) {

        cluster = st->labels[i]; 

        st->sizes[cluster]++;
        
    }

}

