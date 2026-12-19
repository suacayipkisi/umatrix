// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#include "umatrix/error_handling/common.h"
#include "umatrix/matrix_types.h"
#include <stdlib.h>
#include "regular_operations.h"

int u_fill(U_Matrix *m, double val){
    if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation <= 0){
	    UM_ASSERT_MSG_LOGICAL(0,
	        "matrix is not initialized, freed or have a problem"
	    );
	    return 0;
	}
    if(!((m->storage == S_DENSE) || (m->storage == S_VECTOR))){
        UM_ASSERT_MSG_LOGICAL(0, "cannot fill sparse with a value");
        return 0;
    }
    
    switch (m->elem) {
    case ELE_REAL:{
        for(int64_t index = 0; index < m->capacity; ++index){
            m->data[index] = val;
        }
        break;
    }
    case ELE_CMPX:{
        for(int64_t index = 0; index < m->capacity; ++index){
            m->data[2 * index] = val;
            m->data[2 * index + 1] = 0.0;
        }
        break;
    }
    case ELE_CMPX_SoA:
        for(int64_t index = 0; index < m->capacity; ++index){
            m->data[index] = val;
            m->data_imag[index] = 0.0;
        }
        break;
    }
    
    return 1;
}

int u_fill_cmpx(U_Matrix*m, double real_val, double imag_val){
    if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation <= 0){
	    UM_ASSERT_MSG_LOGICAL(0,
	        "matrix is not initialized, freed or have a problem"
	    );
	    return 0;
	}
    if(!((m->storage == S_DENSE) || (m->storage == S_VECTOR))){
        UM_ASSERT_MSG_LOGICAL(0, "cannot fill sparse with a value");
        return 0;
    }
    
    if(m->elem == ELE_REAL){
        UM_ASSERT_MSG_LOGICAL(0, "cannot fill real matrix with a complex val");
        return 0;
    }
    
    switch (m->elem) {
    case ELE_REAL:{
        return 0;
    }
    case ELE_CMPX:{
        for(int64_t index = 0; index < m->capacity; ++index){
            m->data[2 * index] = real_val;
            m->data[2 * index + 1] = imag_val;
        }
        break;
    }
    case ELE_CMPX_SoA:
        for(int64_t index = 0; index < m->capacity; ++index){
            m->data[index] = real_val;
            m->data_imag[index] = imag_val;
        }
        break;
    }
    
    return 1;
}

int u_zeros(U_Matrix *m){
    if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation <= 0){
	    UM_ASSERT_MSG_LOGICAL(0,
	        "matrix is not initialized, freed or have a problem"
	    );
	    return 0;
	}
    switch (m->storage){
    case S_DENSE:
    case S_VECTOR:{
        switch (m->elem) {
        case ELE_REAL:{
            for(int64_t index = 0; index < m->capacity; ++index){
                m->data[index] = 0.0;
            }
            break;
        }
        case ELE_CMPX:{
            for(int64_t index = 0; index < m->capacity; ++index){
                m->data[2 * index] = 0.0;
                m->data[2 * index + 1] = 0.0;
            }
            break;
        }
        case ELE_CMPX_SoA:{
            for(int64_t index = 0; index < m->capacity; ++index){
                m->data[index] = 0.0;
                m->data_imag[index] = 0.0;
            }
            break;
        }
        }
        break;
    }
    case S_SPARSE_COO:
    case S_VEC_SPARSE_COO:
    case S_SPARSE_CSR:{
        int64_t var = m->variation;
        U_Storage store_type = m->storage;
        U_Elem ele_type = m->elem;
        int32_t rows = m->rows;
        int32_t cols = m->cols;
        int freen = u_free_null(m);
        if(!freen){
            m->variation = -2;
            UM_CHECK(0, UM_ERR_FREENULL, "FREENULL", "freenull failed");
            return 0;
        }
        *m = (U_Matrix){0};
        int initn = u_init(m, store_type, ele_type, rows, cols);
        if(!initn){
            m->variation = -2;
            UM_CHECK(0, UM_ERR_INIT, "INIT", "init failed");
            return 0;
        }
        m->variation = var + 1;
    }
    }
    return 1;
}

int u_identity(U_Matrix *m){
    if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation <= 0){
	    UM_ASSERT_MSG_LOGICAL(0,
	        "matrix is not initialized, freed or have a problem"
	    );
	    return 0;
	}
    if(m->rows != m->cols){
        UM_ASSERT_MATH(0,
            "an identity matrix must be a square matrix"
        );
        return 0;
    }
    
    switch (m->storage) {
    case S_DENSE:
    {
        switch (m->elem) {
        case ELE_REAL:{
            for(int32_t i = 0; i < m->rows; ++i){
                for(int32_t j = 0; j < m->cols; ++j){
                    const int64_t idx = (int64_t)i * m->cols + j;
                    const int64_t data_idx = idx;
                    m->data[data_idx] = (i == j ? 1.0 : 0.0);
                }
            }
            break;
        }
        case ELE_CMPX:{
            for(int32_t i = 0; i < m->rows; ++i){
                for(int32_t j = 0; j < m->cols; ++j){
                    const int64_t idx = (int64_t)i * m->cols + j;
                    const int64_t data_idx = 2 * idx;
                    m->data[data_idx] = (i == j ? 1.0 : 0.0);
                    m->data[data_idx + 1] = 0.0;
                }
            }
            break;
        }
        case ELE_CMPX_SoA:{
            for(int32_t i = 0; i < m->rows; ++i){
                for(int32_t j = 0; j < m->cols; ++j){
                    const int64_t idx = (int64_t)i * m->cols + j;
                    const int64_t data_idx = idx;
                    m->data[data_idx] = (i == j ? 1.0 : 0.0);
                    m->data_imag[idx] = 0.0;
                }
            }
            break;
        }
        }
        break;
    }
    case S_SPARSE_COO:{
        if(0 == u_reserve(m, m->rows)){
            return 0;
        }
        
        switch (m->elem) {
        case ELE_REAL:{
            for(int32_t i = 0; i < m->cols; ++i){
                const int64_t k = i;
                m->row_idx[k] = i;
                m->col_idx[k] = i;
                m->data[k] = 1.0;
            }
            break;
        }
        case ELE_CMPX:{
            for(int32_t i = 0; i < m->cols; ++i){
                const int64_t k = i;
                m->row_idx[k] = i;
                m->col_idx[k] = i;
                m->data[2 * k] = 1.0;
                m->data[2 * k + 1] = 0.0;
            }
            break;
        }
        case ELE_CMPX_SoA:{
            for(int32_t i = 0; i < m->cols; ++i){
                const int64_t k = i;
                m->row_idx[k] = i;
                m->col_idx[k] = i;
                m->data[k] = 1.0;
                m->data_imag[k] = 0.0;
            }
            break;
        }
        }
        
        m->nnz = m->cols;
        m->sorted = 1;
        m->variation += 1;
        break;
    }
    case S_SPARSE_CSR:{
        if(0 == u_reserve(m, m->rows)){
            return 0;
        }
        if(m->sorted == 0){
            int64_t *new_row_ptr = um_alloc_array(
                (int64_t)m->rows + 1, sizeof(*m->row_ptr)
            );
            if(new_row_ptr == NULL){
                UM_ASSERT_MSG_MEMORY(0,
                    "failed to allocate row_ptr for %dx%d CSR identity matrix",
                    m->rows, m->cols
                );
                return 0;
            }
            free(m->row_idx);
            m->row_ptr = new_row_ptr;
        }
        
        switch (m->elem) {
        case ELE_REAL:{
            for(int32_t i = 0; i < m->cols; ++i){
                const int64_t k = i;
                m->row_ptr[k] = k;
                m->col_idx[k] = i;
                m->data[k] = 1.0;
            }
            break;
        }
        case ELE_CMPX:{
            for(int32_t i = 0; i < m->cols; ++i){
                const int64_t k = i;
                m->row_ptr[k] = k;
                m->col_idx[k] = i;
                m->data[2 * k] = 1.0;
                m->data[2 * k + 1] = 0.0;
            }
            break;
        }
        case ELE_CMPX_SoA:{
            for(int32_t i = 0; i < m->cols; ++i){
                const int64_t k = i;
                m->row_ptr[k] = k;
                m->col_idx[k] = i;
                m->data[k] = 1.0;
                m->data_imag[k] = 0.0;
            }
            break;
        }
        }
        
        m->row_ptr[m->cols] = m->cols;
        m->nnz = m->cols;
        m->sorted = 1;
        m->variation += 1;
        break;
    }
    case S_VEC_SPARSE_COO:
    case S_VECTOR:{
        const char *store_type = u_get_store_type(m);
        UM_ASSERT_MATH(0,
            "a vector cannot be an identity matrix storage:%s",
            store_type
        );
        return 0;
    }
    }
    return 1;
}

void u_transpose(const U_Matrix *T, U_Matrix a);

void u_convert_to_cmpx(U_Matrix *m);

void u_give_order(U_Matrix *m);

void u_convert_matrix_type(U_Matrix *m, U_Storage store_new, U_Elem ele_new);

void u_add(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);

void u_sub(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);

void u_scale(U_Matrix *b, const U_Matrix *a, double k);

void u_scale_cmpx(U_Matrix *b, const U_Matrix *a, double k_real, double k_imag);


void u_mult(U_Matrix *c, const U_Matrix *a, const U_Matrix *b);






/* ========================================================================== */
/* ========================================================================== */
/* ===SMALL TYPES============================================================ */






void ux_fill(U_Matrix_X *m, double val);

void ux_fill_cmpx(U_Matrix_X_Cmpx *m, double real_val, double imag_val);

void ux_zeros(U_Matrix_X *m);

void ux_zeros_cmpx(U_Matrix_X_Cmpx *m);

void ux_identity(U_Matrix_X *m);

void ux_identity_cmpx(U_Matrix_X_Cmpx *m);

void ux_transpose(U_Matrix_X *T, U_Matrix_X a);

void ux_transpose_cmpx(U_Matrix_X_Cmpx *T, U_Matrix_X_Cmpx a);

void ux_convert_to_cmpx(U_Matrix_X *m, U_Matrix_X_Cmpx *cmpx);

void ux_set_val(U_Matrix_X *m, int32_t i, int32_t j, double val);

void ux_set_val_cmpx(U_Matrix_X_Cmpx *m, int32_t i, int32_t j,
    double real_val, double imag_val
);

void ux_add(U_Matrix_X *c, U_Matrix_X *a, U_Matrix_X *b);

void ux_sub(U_Matrix_X *c, U_Matrix_X*a, U_Matrix_X *b);

void ux_scale(U_Matrix_X *b, U_Matrix_X *a, double k);

void ux_scale_cmpx(U_Matrix_X *b, U_Matrix_X *a, double k_real, double k_imag);

void ux_mult(U_Matrix_X *c, U_Matrix_X *a, U_Matrix_X *b);
