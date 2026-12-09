/* Binary I/O shared by all versions. Little-endian files:
 *   points: "KKMPNT01" | uint64 n | uint64 d | n*d float64, row major
 *   labels: "KKMLBL01" | uint64 n | n int32
 * All functions return IO_OK on success, an error code on error (message on stderr,
 * nothing allocated). */

#ifndef KKM_IO_H
#define KKM_IO_H

#include <stdint.h>

// Return codes used for the I/O functions 
typedef enum {
    IO_OK = 0,
    IO_ERR_OPEN,
    IO_ERR_READ,
    IO_ERR_WRITE,
    IO_ERR_ALLOC,
} io_status_t;

// Read a points file; *X is allocated here, the caller frees it.
io_status_t read_points(const char *path, int32_t *n, int32_t *d, double **X);

/* Read a labels file and check it has n labels in 0..k-1.
 * labels is a buffer of n int32 owned by the caller: read_labels only fills it.
 *   in : path, n (expected), k
 *   out: labels (n), valid only on IO_OK; on error its contents are undefined,
 *        but the buffer still belongs to the caller */
io_status_t read_labels(const char *path, int32_t n, int32_t k, int32_t *labels);

/* Write a labels file; on error the partial file is removed.
 *   in : path, n, labels (n) */
io_status_t write_labels(const char *path, int32_t n, const int32_t *labels);

// Convert an io_statuts_t to string
const char *io_status_string(io_status_t status);

#endif
