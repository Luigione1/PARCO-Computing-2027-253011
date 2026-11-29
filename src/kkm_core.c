#include <stdlib.h>

#include "kkm.h"

/* D(i, c) = P_i - 2 E_ic + C_c, one value at a time (D is never stored).
 *   in : P, E, C, k, local row i, cluster c
 *   ret: D(i, c) */
static inline real dist(const real *P, const real *E, const real *C, int32_t k, int32_t i, int32_t c){

    return P[i] - 2 * E[(size_t)i * k + c] + C[c];

}
