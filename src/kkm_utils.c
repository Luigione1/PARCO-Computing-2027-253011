#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <assert.h>

#include "kkm.h"
#include "kkm_utils.h"

static void *alloc_array(size_t count, size_t elem, const char *name) {

    assert(elem > 0);

    if (count > SIZE_MAX / elem) {
        fprintf(stderr, "%s: %zu elements of %zu bytes overflow size_t\n", name, count, elem);
        return NULL;
    }

    void *ptr = malloc(count * elem);

    if (ptr == NULL) {
        fprintf(stderr, "%s: failed to malloc\n", name);
        return NULL;
    }

    return ptr;
}

int kkm_alloc(kkm_constants_t *cst, kkm_state_t *st) {
    // n, n_loc, k, r0 already set and initialized

    assert (cst != NULL);
    assert (st != NULL);
    assert (cst->n > 0);
    assert (cst->k > 0);
    assert (cst->n_loc > 0);
    assert (cst->r_0 <= cst->n - cst->n_loc);
    assert (cst->r_0 >= 0);

    assert (cst->K == NULL);
    assert (cst->P == NULL);
    assert (st->C == NULL);
    assert (st->E == NULL);
    assert (st->labels == NULL);
    assert (st->sizes == NULL);

    // -------------- CONSTANTS --------------------------------------------------

    cst->K = alloc_array((size_t)cst->n_loc * cst->n, sizeof *cst->K, "K");
    if (cst->K == NULL) goto fail;

    cst->P = alloc_array((size_t)cst->n_loc, sizeof *cst->P, "P");
    if (cst->P == NULL) goto fail;


    // -------------- STATE ------------------------------------------------------

    st->labels = alloc_array((size_t)cst->n, sizeof *st->labels, "labels");
    if (st->labels == NULL) goto fail;

    st->E = alloc_array((size_t)cst->n_loc * cst->k, sizeof *st->E, "E");
    if (st->E == NULL) goto fail;

    st->C = alloc_array((size_t)cst->k, sizeof *st->C, "C");
    if (st->C == NULL) goto fail;

    st->sizes = alloc_array((size_t)cst->k, sizeof *st->sizes, "sizes");
    if (st->sizes == NULL) goto fail;

    return 0;


fail:

    kkm_free(cst, st);
    return -1;

}

void kkm_free(kkm_constants_t *cst, kkm_state_t *st) {

    assert (cst != NULL);
    assert (st != NULL);

    free (cst->K);
    cst->K = NULL;

    free (cst->P);
    cst->P = NULL;

    free (st->C);
    st->C = NULL;

    free (st->E);
    st->E = NULL;

    free (st->labels);
    st->labels = NULL;

    free (st->sizes);
    st->sizes = NULL;
    
}