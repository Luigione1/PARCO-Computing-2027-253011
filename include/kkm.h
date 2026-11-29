/* Kernel k-means core: data structures and the functions of one iteration,
 * shared by the serial, OpenMP and MPI versions. */

#ifndef KKM_H
#define KKM_H

#include <stdint.h>

/* Type of K, E, C and of their sums. double: close to the float64 oracle. */
typedef double real;

/* Read-only once K is built. Each process owns rows [r_0, r_0 + n_loc) of K
 * (serial: r_0 = 0, n_loc = n). */
typedef struct kkm_constants_t{
    real *K;         // n_loc x n, row major, full rows; K[(size_t)i * n + j]
    int32_t n;       // number of points
    int32_t k;       // number of clusters
    int32_t n_loc;   // rows of K owned here
    int32_t r_0;     // global index of local row 0
    real *P;         // diag(K), n_loc (TBD: all ones for RBF)
} kkm_constants_t;

/* Rewritten at every iteration. labels + sizes are the implicit V. */
typedef struct kkm_state_t {
    int32_t *labels; // n, cluster of each point (0..k-1), full vector everywhere
    int32_t *sizes;  // k, points per cluster
    real *E;         // n_loc x k, E = K V^T, E[(size_t)i * k + c]
    real *C;         // k, C tilde (third term of d(i,c))
} kkm_state_t;

/* Iteration order: compute_E -> compute_C -> objective -> argmin -> compute_sizes.
 * Buffers are allocated by the caller; no function below allocates. */

/* Build the local rows of K (once).
 *   in : X (n x d, all points), d, gamma, cst->n, n_loc, r_0
 *   out: cst->K, cst->P */
void compute_K (kkm_constants_t *cst, const double *X, int32_t d, real gamma);

/* E = K V^T: E[i][c] = mean of K[i][j] over the j in cluster c.
 *   in : cst->K, st->labels, st->sizes
 *   out: st->E */
void compute_E (const kkm_constants_t *cst, kkm_state_t *st);

/* C tilde = V z: C[c] = mean of E[i][labels[i]] over the i in cluster c.
 *   in : st->E, st->labels, st->sizes
 *   out: st->C
 * MPI: Allreduce between the sums and the division by sizes. */
void compute_C (const kkm_constants_t *cst, kkm_state_t *st);

/* Objective J = sum_i D(i, labels[i]), before the argmin (old labels).
 *   in : st->E, st->C, st->labels, cst->P
 *   ret: J over the local rows (must never increase) */
real objective (const kkm_constants_t *cst, const kkm_state_t *st);

/* New label of each local point: argmin_c D(i, c), ties to the smallest c.
 *   in : st->E, st->C, cst->P
 *   out: st->labels[r_0 .. r_0 + n_loc - 1]
 *   ret: number of labels changed */
int32_t argmin (const kkm_constants_t *cst, kkm_state_t *st);

/* Recount the points per cluster (= rebuild V).
 *   in : st->labels
 *   out: st->sizes */
void compute_sizes(const kkm_constants_t *cst, kkm_state_t *st);

#endif
