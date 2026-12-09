#include <inttypes.h>  
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

#include "kkm_io.h"

static const char MAGIC_POINTS[] = "KKMPNT01";
static const char MAGIC_LABELS[] = "KKMLBL01";
enum { MAGIC_LEN = 8 };

/* Read a points file (format and contract in kkm_io.h). */
io_status_t read_points(const char *path, int32_t *n, int32_t *d, double **X) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        return IO_ERR_OPEN;
    }

    char magic[MAGIC_LEN];
    uint64_t n64, d64;
    size_t count;
    double *x = NULL;               // *X is written only on success

    // Every fread is checked: fewer elements than requested = truncated file.
    // memcmp, not strcmp: the magic has no '\0'.
    if (fread(magic, 1, MAGIC_LEN, f) != MAGIC_LEN || memcmp(magic, MAGIC_POINTS, MAGIC_LEN) != 0) {
        fprintf(stderr, "%s: not a points file (bad magic)\n", path);
        goto fail;
    }
    if (fread(&n64, sizeof n64, 1, f) != 1 || fread(&d64, sizeof d64, 1, f) != 1) {
        fprintf(stderr, "%s: truncated header\n", path);
        goto fail;
    }
    // n, d must fit in int32_t (otherwise they would wrap to negative values).
    if (n64 == 0 || d64 == 0 || n64 > INT32_MAX || d64 > INT32_MAX) {
        fprintf(stderr, "%s: invalid size n=%" PRIu64 " d=%" PRIu64 "\n", path, n64, d64);
        goto fail;
    }
    // Overflow check before the multiplication, not after.
    count = (size_t)n64 * (size_t)d64;
    if (count > SIZE_MAX / sizeof *x) {
        fprintf(stderr, "%s: n*d too large\n", path);
        goto fail;
    }

    x = malloc(count * sizeof *x);
    if (x == NULL) {
        fprintf(stderr, "%s: cannot allocate %zu bytes\n", path, count * sizeof *x);
        free(x);
        fclose(f);
        return IO_ERR_ALLOC;
    }
    if (fread(x, sizeof *x, count, f) != count) {
        fprintf(stderr, "%s: truncated data, expected %zu values\n", path, count);
        goto fail;
    }

    fclose(f);
    *n = (int32_t)n64;
    *d = (int32_t)d64;
    *X = x;
    return IO_OK;

fail:                               // single cleanup path; free(NULL) is a no-op
    free(x);
    fclose(f);
    return IO_ERR_READ;
}

/* Read a labels file (format and contract in kkm_io.h).
 * Empty clusters are not rejected: that is a policy of the algorithm. */
io_status_t read_labels(const char *path, int32_t n, int32_t k, int32_t *labels) {

    assert (labels != NULL);

    if (n <= 0 || k <= 0) {
        fprintf(stderr, "read_labels: invalid n=%" PRId32 " or k=%" PRId32 "\n", n, k);
        return IO_ERR_READ;
    }

    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        return IO_ERR_OPEN;
    }

    char magic[MAGIC_LEN];
    uint64_t n64;

    if (fread(magic, 1, MAGIC_LEN, f) != MAGIC_LEN || memcmp(magic, MAGIC_LABELS, MAGIC_LEN) != 0) {
        fprintf(stderr, "%s: not a labels file (bad magic)\n", path);
        goto fail;
    }
    if (fread(&n64, sizeof n64, 1, f) != 1) {
        fprintf(stderr, "%s: truncated header\n", path);
        goto fail;
    }
    if (n64 != (uint64_t)n) {
        fprintf(stderr, "%s: %" PRIu64 " labels, expected %" PRId32 " (labels of another dataset?)\n",
                path, n64, n);
        goto fail;
    }

    if (fread(labels, sizeof *labels, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "%s: truncated data, expected %" PRId32 " labels\n", path, n);
        goto fail;
    }
    // A label outside 0..k-1 would later index sizes[] and C[] out of bounds.
    for (int32_t i = 0; i < n; i++) {
        if (labels[i] < 0 || labels[i] >= k) {
            fprintf(stderr, "%s: label %" PRId32 " at position %" PRId32 " is outside 0..%" PRId32 "\n",
                    path, labels[i], i, k - 1);
            goto fail;
        }
    }

    fclose(f);
    return IO_OK;

fail:
    fclose(f);
    return IO_ERR_READ;
}

/* Write a labels file (format and contract in kkm_io.h).
 * In MPI only one rank calls it. */
io_status_t write_labels(const char *path, int32_t n, const int32_t *labels)
{
    if (n <= 0 || labels == NULL) {
        fprintf(stderr, "write_labels: invalid n=%" PRId32 " or NULL labels\n", n);
        return IO_ERR_WRITE;
    }

    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        perror(path);
        return IO_ERR_OPEN;
    }

    uint64_t n64 = (uint64_t)n;     // the header field is 8 bytes, not 4

    if (fwrite(MAGIC_LABELS, 1, MAGIC_LEN, f) != MAGIC_LEN
        || fwrite(&n64, sizeof n64, 1, f) != 1
        || fwrite(labels, sizeof *labels, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "%s: write error\n", path);
        fclose(f);
        remove(path);               // no partial .lbs that looks valid
        return IO_ERR_WRITE;
    }
    // fwrite only fills a buffer: errors such as a full disk can show up here.
    if (fclose(f) != 0) {
        perror(path);
        remove(path);
        return IO_ERR_WRITE;
    }
    return IO_OK;
}

const char *io_status_string(io_status_t status) {
    switch(status) {
        case IO_OK: return "IO_OK";
        case IO_ERR_OPEN: return "IO_ERR_OPEN";
        case IO_ERR_READ: return "IO_ERR_READ";
        case IO_ERR_WRITE: return "IO_ERR_WRITE";
        case IO_ERR_ALLOC: return "IO_ERR_ALLOC";
        default: return "Unknown IO status";
    }
}
