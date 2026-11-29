/* Binary I/O shared by all versions. Little-endian files:
 *   points: "KKMPNT01" | uint64 n | uint64 d | n*d float64, row major
 *   labels: "KKMLBL01" | uint64 n | n int32
 * All functions return 0 on success, -1 on error (message on stderr,
 * nothing allocated). */

#ifndef KKM_IO_H
#define KKM_IO_H

#include <stdint.h>

/* Read a points file; *X is allocated here, the caller frees it.
 *   in : path
 *   out: *n, *d, *X (n x d) */
int read_points(const char *path, int32_t *n, int32_t *d, double **X);

/* Read a labels file and check it has n labels in 0..k-1;
 * *labels is allocated here, the caller frees it.
 *   in : path, n (expected), k
 *   out: *labels (n) */
int read_labels(const char *path, int32_t n, int32_t k, int32_t **labels);

/* Write a labels file; on error the partial file is removed.
 *   in : path, n, labels (n) */
int write_labels(const char *path, int32_t n, const int32_t *labels);

#endif
