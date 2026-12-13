// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#include "umatrix/common.h"
#include "umatrix/elemental.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "basic.h"

static inline int elimination_matrix_det(U_Matrix *m, U_Matrix *result){
    size_t cols = m->cols;
    size_t rows = m->rows;
    int sign = 1;

    // copy m into result
    for(size_t r = 0; r < rows; ++r){
        for(size_t c = 0; c < cols; ++c){
            result->data[r * cols + c] = m->data[r * m->stride + c];
        }
    }

    for(size_t index = 0; index < rows; ++index){
        size_t bigger_row = index;
        double max_val = fabs(result->data[index * cols + index]);
        for(size_t row = index + 1; row < rows; ++row){
            double val = fabs(result->data[row * cols + index]);
            if(val > max_val){
                max_val = val;
                bigger_row = row;
            }
        }

        if(max_val == 0.0){
            return 0;
        }

        if(index != bigger_row){
            sign = -sign;
            for(size_t col_index = index; col_index < cols; ++col_index){
                double temp = result->data[index * cols + col_index];
                result->data[index * cols + col_index] = result->data[bigger_row * cols + col_index];
                result->data[bigger_row * cols + col_index] = temp;
            }
        }

        double pivot = result->data[index * cols + index];
        for(size_t row_index = index + 1; row_index < rows; ++row_index){
            double mult_val = -(result->data[row_index * cols + index] / pivot);
            result->data[row_index * cols + index] = 0.0;
            for(size_t col_index = index + 1; col_index < cols; ++col_index){
                result->data[row_index * cols + col_index] += mult_val * result->data[index * cols + col_index];
            }
        }
    }
    return sign;
}

double um_det(U_Matrix *a){
    UM_ASSERT_NOT_NULL(a);
    UM_ASSERT_NOT_NULL(a->data);
    UM_CHECK(a->cols == a->rows, UM_ERR_NOT_SQUARE, "DIM",
             "Determinant requires square matrix (nxn), given: %zux%zu", a->rows, a->cols);
    if(a->rows == 0){
        return 1.0;
    }
    U_Matrix matrix = um_calloc(a->rows, a->cols);
    int sign = elimination_matrix_det(a, &matrix);
    if(sign == 0){
        um_free_null(&matrix);
        return 0.0;
    }
    double det = (double)sign;
    for(size_t index = 0; index < matrix.cols; ++index){
        det *= matrix.data[index * matrix.cols + index];
    }
    um_free_null(&matrix);
    return det;
}
