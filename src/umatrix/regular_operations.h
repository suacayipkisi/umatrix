// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#ifndef REGULAR_OPERATIONS_H_
#define REGULAR_OPERATIONS_H_

#include "umatrix/matrix_types.h"
#include <stdint.h>

/* fill matrix with a value */
int u_fill(U_Matrix *m, double val);
int u_fill_cmpx(U_Matrix *m, double real_val, double imag_val);

/* fill all values in matrix as zero */
int u_zeros(U_Matrix *m);

/* set matrix as identity matrix */
int u_identity(U_Matrix *m);

/* transpose the matrix */
int u_transpose(U_Matrix *T, const U_Matrix a);

/* convert a real matrix to the complex matrix */
int u_convert_to_cmpx(U_Matrix *m);

/* give order to a sparse matrix (COO or CSR) */
int u_give_order(U_Matrix *m);

/* convert a matrix's type. 
 * Some converting options are not available
 * (like converting a complex matrix to a real matrix) 
 */
int u_convert_matrix_type(U_Matrix *m, U_Storage store_new, U_Elem ele_new);

/* 
 * BASIC MATRIX OPERATIONS
 */
 
/* add two matrix, c = a + b */
int u_add(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);

/* substract two matrix, c = a - b */
int u_sub(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);

/* scale matrix with a value, b = k * a */
int u_scale(U_Matrix *b, const U_Matrix *a, double k);
int u_scale_cmpx(U_Matrix *b, const U_Matrix *a, double k_real, double k_imag);

/* multiplicate two matrix, c = a * b */
int u_mult(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);






/* ========================================================================== */
/* ========================================================================== */
/* ===|Small Types|========================================================== */
/* ========================================================================== */
/* ========================================================================== */






/* fill matrix with a value */
int ux_fill(U_Matrix_X *m, double val);
int ux_fill_cmpx(U_Matrix_X_Cmpx *m, double real_val, double imag_val);

/* fill all values in matrix as zero */
int ux_zeros(U_Matrix_X *m);
int ux_zeros_cmpx(U_Matrix_X_Cmpx *m);

/* set matrix as identity matrix */
int ux_identity(U_Matrix_X *m);
int ux_identity_cmpx(U_Matrix_X_Cmpx *m);

/* transpose the matrix */
int ux_transpose(U_Matrix_X *T, const U_Matrix_X a);
int ux_transpose_cmpx(U_Matrix_X_Cmpx *T, const U_Matrix_X_Cmpx a);

/* convert a real matrix to the complex matrix */
int ux_convert_to_cmpx(const U_Matrix_X *m, U_Matrix_X_Cmpx *cmpx);

/* 
 * BASIC MATRIX OPERATIONS
 */


int ux_add(U_Matrix_X *c, const U_Matrix_X *a, const U_Matrix_X *b);

int ux_sub(U_Matrix_X *c, const U_Matrix_X*a, const U_Matrix_X *b);

int ux_scale(U_Matrix_X *b, const U_Matrix_X *a, double k);

int ux_scale_cmpx(U_Matrix_X *b, const U_Matrix_X *a, 
    double k_real, double k_imag
);

int ux_mult(U_Matrix_X *c, const U_Matrix_X *a, const U_Matrix_X *b);






/* ========================================================================== */
/* ========================================================================== */
/* ===|Container Type For Small Matrices|==================================== */
/* ========================================================================== */
/* ========================================================================== */






/* fill matrix with a value */
int uxc_fill(UX_Container *cont, int32_t m, double val);
int uxc_fill_cmpx(UX_Container_Cmpx *cont, int32_t m,
    double real_val, double imag_val
);

/* fill all values in matrix as zero */
int uxc_zeros(UX_Container *cont, int32_t m);
int uxc_zeros_cmpx(UX_Container_Cmpx *cont, int32_t m);

/* set matrix as identity matrix */
int uxc_identity(UX_Container *cont, int32_t m);
int uxc_identity_cmpx(UX_Container_Cmpx *cont, int32_t m);

/* transpose the matrix */
int uxc_transpose(UX_Container *cont, int32_t a, int32_t T);
int uxc_transpose_cmpx(UX_Container_Cmpx *cont, int32_t a, int32_t T);

/* convert a real matrix to the complex matrix */
int uxc_convert_to_cmpx(UX_Container_Cmpx, int32_t m, int32_t cmpx);

/* 
 * BASIC MATRIX OPERATIONS
 */


int uxc_add(UX_Container *cont, int c, int a, int *b);

int uxc_sub(UX_Container *cont, int c, int a, int b);

int uxc_scale(UX_Container *cont, int b, int a, double k);

int uxc_scale_cmpx(UX_Container *cont, int b, int a, 
    double k_real, double k_imag
);

int uxc_mult(UX_Container *cont, int c, int a, int b);

#endif // REGULAR_OPERATIONS_H_
