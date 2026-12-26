// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi


/* ========================================================================== */
/* This file shows how to define a matrix (init), how to assign a value in that
 * matrix and how to reach a spesific value in that matrix.
 *
 * Priting into terminal is not provided by library becuase most of the time
 * user will try to handle huge matrices and screens are not good choice to
 * show them. If user dealing with small matrices, in that case user can write
 * its own terminal printer fuction which is too easy as you can see.
 *
 * UMATRIX will provide a file export for matrices to store in disk to be able
 * to use them again.
 */
/* ========================================================================== */

#include "umatrix/matrix_types.h"
#include <stdio.h>
#include <stdlib.h>

int main(void){
    U_Matrix m;
    u_init(&m, S_SPARSE_COO, ELE_REAL, 3, 4);            // check does returns 1
    u_set_val(&m, 0, 3, 13548.56789);                    // check does returns 1
    
    // a simple matrirx printer into terminal
    for(int i = 0; i < 3; ++i){
        for(int j = 0; j < 4; ++j){
            U_INDEX_ADDRESS ia = u_at(&m, i, j);         // check does returns 1
            double val = (ia.address == NULL ? 0 : *ia.address);
            printf("%f\t", val);
        }
        puts("");
    }
    u_free_null(&m);                                     // check does returns 1
    
    return EXIT_SUCCESS;
}
