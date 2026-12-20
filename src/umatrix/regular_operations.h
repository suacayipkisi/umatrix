// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#ifndef REGULAR_OPERATIONS_H_
#define REGULAR_OPERATIONS_H_

#include "umatrix/matrix_types.h"

/* fill matrix with a value */
int u_fill(U_Matrix *m, double val);
int u_fill_cmpx(U_Matrix *m, double real_val, double imag_val);

/* fill all values in matrix as zero */
int u_zeros(U_Matrix *m);

/* set matrix as identity matrix */
int u_identity(U_Matrix *m);

/* transpose the matrix */
void u_transpose(U_Matrix *T, const U_Matrix a);

/* convert a real matrix to the complex matrix */
void u_convert_to_cmpx(U_Matrix *m);

/* give order to a sparse matrix (COO or CSR) */
void u_give_order(U_Matrix *m);

/* convert a matrix's type. 
 * Some converting options are not available
 * (like converting a complex matrix to a real matrix) 
 */
void u_convert_matrix_type(U_Matrix *m, U_Storage store_new, U_Elem ele_new);



/* 
 * BASIC MATRIX OPERATIONS
 */
 
/* add two matrix, c = a + b */
void u_add(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);

/* substract two matrix, c = a - b */
void u_sub(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);

/* scale matrix with a value, b = k * a */
void u_scale(U_Matrix *b, const U_Matrix *a, double k);
void u_scale_cmpx(U_Matrix *b, const U_Matrix *a, double k_real, double k_imag);

/* multiplicate two matrix, c = a * b */
void u_mult(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);






/* ========================================================================== */
/* ========================================================================== */
/* ===SMALL TYPES============================================================ */






/* fill matrix with a value */
void ux_fill(U_Matrix_X *m, double val);
void ux_fill_cmpx(U_Matrix_X_Cmpx *m, double real_val, double imag_val);

/* fill all values in matrix as zero */
void ux_zeros(U_Matrix_X *m);
void ux_zeros_cmpx(U_Matrix_X_Cmpx *m);

/* set matrix as identity matrix */
void ux_identity(U_Matrix_X *m);
void ux_identity_cmpx(U_Matrix_X_Cmpx *m);

/* transpose the matrix */
void ux_transpose(U_Matrix_X *T, const U_Matrix_X a);
void ux_transpose_cmpx(U_Matrix_X_Cmpx *T, const U_Matrix_X_Cmpx a);

/* convert a real matrix to the complex matrix */
void ux_convert_to_cmpx(const U_Matrix_X *m, U_Matrix_X_Cmpx *cmpx);

void ux_set_val(U_Matrix_X *m, int32_t i, int32_t j, double val);

void ux_set_val_cmpx(U_Matrix_X_Cmpx *m, int32_t i, int32_t j,
    double real_val, double imag_val
);

/* 
 * BASIC MATRIX OPERATIONS
 */


void ux_add(U_Matrix_X *c, const U_Matrix_X *a, const U_Matrix_X *b);

void ux_sub(U_Matrix_X *c, const U_Matrix_X*a, const U_Matrix_X *b);

void ux_scale(U_Matrix_X *b, const U_Matrix_X *a, double k);

void ux_scale_cmpx(U_Matrix_X *b, const U_Matrix_X *a, 
    double k_real, double k_imag
);

void ux_mult(U_Matrix_X *c, const U_Matrix_X *a, const U_Matrix_X *b);






#endif
