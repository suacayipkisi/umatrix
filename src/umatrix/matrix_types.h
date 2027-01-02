// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#ifndef MATRIX_TYPES_H_
#define MATRIX_TYPES_H_

#include "umatrix/error_handling/common.h"
#include <stddef.h>
#include <stdint.h>

typedef enum U_Storage{
    S_DENSE = 0,
    S_SPARSE_COO,		/* row_idx[nnz], col_idx[nnz] */
    S_SPARSE_CSR,		/* row_ptr[rows + 1] or row_ptr[nnz] if unsorted */
    S_VECTOR,           /* vectors are just matrices */
    S_VEC_SPARSE_COO,
} U_Storage;

typedef enum U_Elem{
    ELE_REAL = 0,
    ELE_CMPX,			/* re, im, re, im, ... */
    ELE_CMPX_SoA,		/* data: re, re, ...; data_imag: im, im, ... */
} U_Elem;

/* variatin | uninitialized 0           |
 *          | -1 if released(freenull)  | -2 if have init problem |
 *          | >= 1 valid                |
 */
/* capacity default 9 */
typedef struct U_Matrix{
    int64_t variation;  /* all changes increases variation */
    U_Storage storage;
    U_Elem elem;
    int32_t rows;
    int32_t cols;

    /* sparse only, all zero | NULL for dense */
    int32_t sorted;     /* default 1 if matrix is dense */
    union {
        int32_t *row_idx; /* COO / VEC_COO: nnz row indices (NULL for dense) */
        int64_t *row_ptr; /* CSR sorted: rows + 1 offsets, row_ptr[rows] == nnz
                           * CSR unsorted: nnz row indices, like COO */
    };
    int32_t *col_idx;   /* NULL if it is dense */
    
    int64_t nnz;		    /* num of stored values | -1 if matrix isn't sparse */
    int64_t capacity;   /* default 9 for sparse */
    
    double *data;		/* dense: rows*cols values | sparse: nnz values.
                 		 * (x2 for complex values)
                 		 */
    double *data_imag;  /* for only complex values if matrix is SoA */
} U_Matrix;

typedef struct U_INDEX_ADDRESS{
    int64_t variation_num;
    double *address;
} U_INDEX_ADDRESS;

static inline int u_addr_is_valid(const U_Matrix *m, U_INDEX_ADDRESS a){
    if(m == NULL){
        UM_ASSERT_MSG_LOGICAL(0, "given matrix does not exist: NULL");
        return 0;
    }
    
    if(m->variation > 0 && m->variation == a.variation_num){
        return 1;
    }
    return 0;
}

typedef U_Matrix U_Vector;

/* 
 * Triplets are special data type for sparse matrices.
 * Instead of using a triplet array, use sparse_coo matrix container
 */

typedef struct U_Triplet{
    int32_t row_idx;
    int32_t col_idx;
    double value;
} U_Triplet;
typedef struct U_Triplet_Cmpx{
    int32_t row_idx;
    int32_t col_idx;
    double real_val;
    double cmpx_val;
} U_Triplet_Cmpx;

/* REACHING AN INDEX AT MATRIX (i, j)
 * 
 * regular 					(i * cols + j)
 
 * regular cmpx real val 	(2 * (i * cols + j))
 * regular cmpx imag val		(2 * (i * cols + j)) + 1
 
 * regular cmpx SoA real val	data[i * cols + j]
 * regular cmpx SoA imag val	data_imag[i * cols + j]
 
 * sparse vals -> they has their own search functions
 * one rule for sparse vals: if a sparse cmpx matrix val is not cmpx,you need
 * to consider or ensure there is a imag value defined as 0.0 and it
 * has an address
 
 * sparse cmpx imag val		(real_val + 1)
 * sparse cmpx SoA imag val	data_imag[k], k is the index of the real value
 * in data
 */

static inline const char *u_get_store_type(const U_Matrix *m){
    switch (m->storage){
    case S_DENSE:           return "DENSE_MATRIX";
    case S_SPARSE_COO:      return "SPARSE_COO_MATRIX";
    case S_SPARSE_CSR:      return "SPARSE_CSR_MATRIX";
    case S_VECTOR:          return "VECTOR";
    case S_VEC_SPARSE_COO:  return "VECTOR_COO";
    }
    return "unknown error";
}

static inline const char *u_get_ele_type(const U_Matrix *m){
    switch (m->elem){
    case ELE_REAL:          return "REAL";
    case ELE_CMPX:          return "COMPLEX";
    case ELE_CMPX_SoA:      return "COMPLEX_SoA";
    }
    return "unknown error";
}


/* ========================================================================== */


/* a vector is a col vector originally */
static inline int u_is_row_vector(const U_Matrix *m) { return m->rows == 1; }
static inline int u_is_col_vector(const U_Matrix *m) { return m->cols == 1; }
static inline int u_is_vector(const U_Matrix *m)
{
    return m->rows == 1 || m->cols == 1;
}

/* O(1) for dense
 * O(logN) for sparse_coo
 * does not exist as a usual use case
 * too slow to use in a loop
 */
U_INDEX_ADDRESS u_at(const U_Matrix *m, int32_t i, int32_t j);

static inline double *u_at_dense(const U_Matrix *m, int32_t i, int32_t j){
    if(m == NULL) {
        UM_ASSERT_NOT_NULL(m);
        return NULL;
    }
    if(i < 0 || j < 0){
        UM_ASSERT_MSG_LOGICAL(0, "index negative (%d, %d)", i, j);
        return NULL;
    } 
    if(i >= m->rows || j>= m->cols){
        UM_ASSERT_BOUNDS(0,
            "given i,j are bigger than given matrix: tried (%d,%d), max(%d,%d)",
            i, j, m->rows, m->cols
        );
        return NULL;
    }
    return &m->data[((int64_t)i * m->cols + j) * (m->elem == ELE_CMPX ? 2 : 1)];
}

/* set infos and allocate memory for matrix, 1 if success */
int u_init(U_Matrix *m, U_Storage store_type, U_Elem ele_type,
    int32_t rows, int32_t cols
);

/* for sparse matrices, reserve
 * 1 if success
 * variation does not changes if a memory or logical problem occours
 * return success increases variation
 */
int u_reserve(U_Matrix *m, int64_t new_container_size);

/* release memory to delete matrix, 1 if success
 * sets variation as -1
 */
int u_free_null(U_Matrix *m);

/* makes able to use an already defined matrix reusable like
 * new init applied
 */
int u_set_reusable(U_Matrix *m, U_Storage storage_type, U_Elem ele_type,
	int32_t rows, int32_t cols
);

/* copy m into out, returns 1 on success and 0 on error */
int u_copy(const U_Matrix *m, U_Matrix *out);

/* set a value in a sparse matrix */
int u_set_val(U_Matrix *m, int32_t i, int32_t j, double val);

/* set a complex value in asparse matrix
 * - overrides values in dense, adds values in sparse
 * - breaks sorted COO matrix sorting, returns error value for sorted COO
 * 
 */
int u_set_val_cmpx(U_Matrix *m, int32_t i, int32_t j,
    double real_val, double imag_val
);

int u_convert_to_cmpx(U_Matrix *m, int isSoA);

/* convert a matrix's type. 
 * Some converting options are not available
 * (like converting a complex matrix to a real matrix) 
 */
int u_convert_matrix_type(U_Matrix *m, U_Storage store_new, U_Elem ele_new);

/* sorts COO and CSR matrices, returns 0 if failed or matrix is dense  */
int u_sort(U_Matrix *m);

/* unsorts CSR matrix (becomes like COO sorted but not signed as sorted)
 * - COO matrix: just sorted sign changes to unsorted
 * - returns 0 if failed ot matrix is dense
 */
int u_unsort(U_Matrix *m);






/* ========================================================================== */
/* ========================================================================== */
/* ===|Small Types|========================================================== */
/* ========================================================================== */
/* ========================================================================== */






/* SMALL TYPES
 * 
 * Small types are exist for making calculations with small matrix and vectors
 * regular U_Matrix type is exist for something like FEM(finite element method)
 * global stiffness matrix which is requires huge matrices for making
 * calculations.
 *
 * If our matrices are not that big, we do not need to use this overengineered
 * method
 * Instead we may need smaller but too many matrices in some circumstances. 
 * Then we need to define methods for these small matrices and vectors too.
 * 
 */

typedef struct U_Matrix_X{
    int32_t rows;
    int32_t cols;
    double *data;
} U_Matrix_X;

typedef U_Matrix_X U_Vector_X;

/* if data_imag = NULL, that meana values are stored in data as
 *                                                       (re+im, re+im, ...)
 */
typedef struct U_Matrix_X_Cmpx{
    int32_t rows;
    int32_t cols;
    double *data;
    double *data_imag;
} U_Matrix_X_Cmpx;

typedef U_Matrix_X_Cmpx U_Vector_X_Cmpx;

/* a vector is a col vector originally */
static inline int ux_is_row_vector(const U_Matrix_X *m) {return m->rows == 1;}
static inline int ux_is_col_vector(const U_Matrix_X *m) {return m->cols == 1;}
static inline int ux_is_vector(const U_Matrix_X *m)
{
    return m->rows == 1 || m->cols == 1;
}

/* grows matrix according to given sizes, safe for integer overflow */
int u_grow_for(U_Matrix *m, int64_t needed);

/* grows matrix 1.5x, safe for integer overflow */
int u_grow(U_Matrix *m);

/* O(1) search
 * - does not checks is given matrix indices are not out of bounds
 * - assumes sended matrix pointer is not NULL
 * does not checks because assumes user will not try to reach an index that
 * out of bounds and sended matrix does not have problem
 */
double *ux_at(U_Matrix_X *m, int32_t i, int32_t j);
double *ux_at_cmpx(U_Matrix_X_Cmpx *m, int32_t i, int32_t j);

/* set infos and allocate memory for matrix */
int ux_init(U_Matrix_X *m, int32_t rows, int32_t cols);
int ux_init_cmpx(U_Matrix_X_Cmpx *m, int32_t rows, int32_t cols, int is_SoA);

/* release memory to delete matrix */
int ux_free_null(U_Matrix_X *m);
int ux_free_null_cmpx(U_Matrix_X_Cmpx *m);

/* copy m into out, returns 1 on success and 0 on error */
int ux_copy(const U_Matrix_X *m, U_Matrix_X *out);
int ux_copy_cmpx(const U_Matrix_X_Cmpx *m, U_Matrix_X_Cmpx *out);

int ux_set_val(U_Matrix_X *m, int32_t i, int32_t j, double val);

int ux_set_val_cmpx(U_Matrix_X_Cmpx *m, int32_t i, int32_t j,
    double real_val, double imag_val
);

/* view over caller-owned memory (stack or heap)
 * - buf must hold rows * cols doubles and outlive the returned matrix
 * - never pass into ux_free_null if datas in stack
 */
static inline U_Matrix_X ux_wrap(double *buf, int32_t rows, int32_t cols){
    return (U_Matrix_X){ .rows = rows, .cols = cols, .data = buf };
}

/* view over caller-owned memory (stack or heap)
 * - buf must hold rows * cols doubles and outlive the returned matrix
 * - if imag_buf is NULL, real_buf must hold 2 * rows * cols doubles
 * - never pass into ux_free_null if datas in stack
 */
static inline U_Matrix_X_Cmpx ux_wrap_cmpx(double *real_buf, double *imag_buf, 
    int32_t rows, int32_t cols
){
    return (U_Matrix_X_Cmpx){ .rows = rows, .cols = cols,
        .data = real_buf, .data_imag = imag_buf 
    };
}

int ux_convert_to_cmpx(U_Matrix_X *m, U_Matrix_X_Cmpx *m_cmpx, int isSoA);






/* ========================================================================== */
/* ========================================================================== */
/* ===|Container Type For Small Matrices|==================================== */
/* ========================================================================== */
/* ========================================================================== */

/* In small types, being logically correct is up to the user:
 * - Not sending a NULL matrix or container
 * - being sure sended indices are not out of bounds
 * - being sure matrix number in container does exists
 * - being sure data pointer in matrices and containers is not NULL
 *
 * For example element stiffness matrices in FEM, those matrices all small like
 * 6x6 or 12x12. in this case we can put bunch of matrices in a container.
 * User may change properties of some elements and this changes only those
 * elements small matrices. Also user may wants to save matrices into disc to
 * use in other calculations later. In this case a container that contains small
 * matrices is a solution.
 */
typedef struct UX_Container{
    U_Matrix_X *matrices;
    double *data;
    int64_t matrix_num; /* numbers of matrix in container */
    int64_t total_data_num;
} UX_Container;

/* - SoA if data_imag is not NULL
 * - if container is SoA, then all matrices are SoA
 */
typedef struct UX_Container_Cmpx{
    U_Matrix_X_Cmpx *matrices;
    double *data;
    double *data_imag;
    int64_t matrix_num; /* numbers of matrix in container */
    int64_t total_data_num;
} UX_Container_Cmpx;



/* reaches values too fast, assumes givem matrix and container does not
 * have any problem
 */
double *uxc_at(UX_Container cont, int64_t matrix_num, int32_t i, int32_t j);
double *uxc_at_cmpx(UX_Container_Cmpx cont, int64_t matrix_num, 
    int32_t i, int32_t j
);

/* user nees to define first matrix in the container
 * just define 1x1 matrix if you don't know size of matrices yet
 */
int uxc_init(UX_Container *cont, int32_t rows, int32_t cols);
int uxc_init_cmpx(
    UX_Container_Cmpx *cont, int32_t rows, int32_t cols, int is_SoA
);

/* releases matrices and container
 * - container struct itself is not freed, only set to zero
 */
int uxc_free_null(UX_Container *cont);
int uxc_free_null_cmpx(UX_Container_Cmpx *cont);

/* copies a container into another container
 * has a loopo that assigns new data poiinters into new container matrices
 */
int uxc_copy(const UX_Container *cont, UX_Container *out);
int uxc_copy_cmpx(const UX_Container_Cmpx *cont, UX_Container_Cmpx *out);

/* sets given value into given matrix in given continer
 * not takes container as a pointer because 
 */
int uxc_set_val(UX_Container *cont, int64_t matrix, int32_t i, int32_t j,
    double val
);
int uxc_set_val_cmpx(UX_Container_Cmpx *cont, int64_t matrix, int32_t i, int32_t j,
    double real_val, double imag_val
);

/* sets a matrix into given container
 * reassigns matrix data pointers becuse of reallocation changes them
 * do not use in a loop, instead use 
 */
int uxc_set_matrix(UX_Container *cont, int32_t rows, int32_t cols);
int uxc_set_matrix_cmpx(UX_Container_Cmpx *cont, int32_t rows, int32_t cols);

/* adds only one ixj matrix into end of the container
 * assumes sended matrix does not broken (row and columns sizes are right)
 * - if matrix and continer SoA situation does not fits(one is SoA, other is
 * not), then container dominates the situation. Also data copy becomes slower.
 */
int uxc_add_matrix(UX_Container *cont, U_Matrix_X *m);
int uxc_add_matrix_cmpx(UX_Container_Cmpx *cont, U_Matrix_X_Cmpx *m);

/* removes only one ixj matrix from end of the container
 * 
 * - gives no change to define what is the ixj sizes becuse container is a
 * LIFO(last in first out) data structure (not forces but library expects user
 * to use like that). Because of that, it gives a chance to copy removed
 * matrix into a given pointer by user
 *
 * decreasing size of an array in heap does not guarantees memory addresses of
 * array members does not change, so it also reassigns the data addresses for
 * every matrix
 */
int uxc_remove_matrix(UX_Container *cont, U_Matrix_X *m);
int uxc_remove_matrix_cmpx(UX_Container_Cmpx *cont, U_Matrix_X_Cmpx *m);

/* seta a container that includes n piece of ixj matrix */
int uxc_setCont_n_sameSize_matrix(
    UX_Container *cont, int32_t n, int32_t rows, int32_t cols
);
int uxc_setCont_n_sameSize_matrix_cmpx(
    UX_Container_Cmpx *cont, int32_t n, int32_t rows, int32_t cols
);

/* adds n piece of ixj matrix into cont */
int uxc_add_n_sameSize_matrix(
    UX_Container *cont, int32_t n, int32_t rows, int32_t cols
);
int uxc_add_n_sameSize_matrix_cmpx(
    UX_Container_Cmpx *cont, int32_t n, int32_t rows, int32_t cols
);

/* copies a into comb and adds b
 * use uxc_convert_to_cmpx for real cont if you need to combine real and cmpx
 */
int uxc_combine_containers(UX_Container *a, UX_Container *b,
    UX_Container *comb
);
int uxc_combine_containers_cmpx(UX_Container_Cmpx *a, UX_Container_Cmpx *b,
    UX_Container_Cmpx *comb
);

/* converts a real container to complex container */
int uxc_convert_to_cmpx(UX_Container *a, UX_Container_Cmpx *b, int isSoA);

#endif // MATRIX_TYPES_H_
