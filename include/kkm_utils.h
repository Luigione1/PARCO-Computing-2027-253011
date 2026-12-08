#ifndef KKM_UTILS_H
#define KKM_UTILS_H

#include "kkm.h"

// Allocate all the variables inside the constant and state struct
int kkm_alloc(kkm_constants_t *cst, kkm_state_t *st);

// Free all the variables inside the constant and state struct
void kkm_free(kkm_constants_t *cst, kkm_state_t *st);


#endif