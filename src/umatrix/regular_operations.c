// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#include "umatrix/common.h"
#include "umatrix/matrix_types.h"
#include "regular_operations.h"

void u_fill(U_Matrix *m, double val){
    if(!((m->storage == S_DENSE) || (m->storage == S_VECTOR))){
        UM_ASSERT_MSG_LOGICAL(0, "cannot fill sparse with a value");
    }
    
    for(int32_t index = 0; index < m->capacity; ++index){
        m->data[index * (m->elem == ELE_CMPX ? 2 : 1)] = val;
        if(m->elem == ELE_CMPX){
            m->data[index * 2 + 1] = 0.0;
        }
        if(m->elem == ELE_CMPX_TAA){
            m->data_imag[index] = 0.0;
        }
    }
}

void u_fill_cmpx(U_Matrix*m, double real_val, double imag_val);

void u_zeros(U_Matrix *m);

void u_identity(U_Matrix *m);

void u_transpose(U_Matrix *T, U_Matrix a);

void u_convert_to_cmpx(U_Matrix *m);

void u_give_order(U_Matrix *m);

void u_convert_matrix_type(U_Matrix *m,
    U_Storage store_old, U_Elem ele_old, U_Storage store_new, U_Elem ele_new
);

void u_set_val(U_Matrix *m, int32_t i, int32_t j, double val);

void u_set_val_cmpx(U_Matrix *m, int32_t i, int32_t j,
    double real_val, double imag_val
);

void u_add(U_Matrix *c, U_Matrix *a, U_Matrix *b);

void u_sub(U_Matrix *c, U_Matrix *a, U_Matrix *b);

void u_scale(U_Matrix *b, U_Matrix *a, double k);

void u_scale_cmpx(U_Matrix *b, U_Matrix *a, double k_real, double k_imag);


void u_mult(U_Matrix *c, U_Matrix *a, U_Matrix *b);






/* ========================================================================== */






void ux_fill(U_Matrix_X *m, double val);

void ux_fill_cmpx(U_Matrix_X_Cmpx *m, double real_val, double imag_val);

void ux_zeros(U_Matrix_X *m);

void ux_zeros_cmpx(U_Matrix_X_Cmpx *m);

void ux_identity(U_Matrix_X *m);

void ux_identity_cmpx(U_Matrix_X_Cmpx *m);

void ux_transpose(U_Matrix_X *T, U_Matrix_X a);

void ux_transpose_cmpx(U_Matrix_X_Cmpx *T, U_Matrix_X_Cmpx a);

void ux_convert_to_cmpx(U_Matrix_X *m, U_Matrix_X_Cmpx *cmpx);

void ux_convert_matrix_type(U_Matrix *m,
    U_Storage store_old, U_Elem ele_old, U_Storage store_new, U_Elem ele_new
);

void ux_set_val(U_Matrix_X *m, int32_t i, int32_t j, double val);

void ux_set_val_cmpx(U_Matrix_X *m, int32_t i, int32_t j,
    double real_val, double imag_val
);

void ux_add(U_Matrix_X *c, U_Matrix_X *a, U_Matrix_X *b);

void ux_sub(U_Matrix_X *c, U_Matrix_X*a, U_Matrix_X *b);

void ux_scale(U_Matrix_X *b, U_Matrix_X *a, double k);

void ux_scale_cmpx(U_Matrix_X *b, U_Matrix_X *a, double k_real, double k_imag);

void ux_mult(U_Matrix_X *c, U_Matrix_X *a, U_Matrix_X *b);
