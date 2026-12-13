// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#include "matrix_types.h"
#include "umatrix/common.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static double *search_val_at_row_index_coo(U_Matrix *m,
	int32_t i, int32_t j, int32_t index_middle
){
	int32_t temp_index = index_middle;
	while(m->row_idx[temp_index] == i){
		if(m->col_idx[temp_index] == j){
			return &m->data[m->elem == ELE_CMPX ? 2 * temp_index : temp_index];
		}
		temp_index--;
	}
	temp_index = index_middle + 1;
	while(m->row_idx[temp_index] == i){
		if(m->col_idx[temp_index] == j){
			return &m->data[m->elem == ELE_CMPX ? 2 * temp_index : temp_index];
		}
		temp_index++;
	}
	return NULL;	
}

static double *search_index_coo(U_Matrix *m, int32_t i, int32_t j){
	int32_t index_low = 0;
	int32_t index_high = m->nnz - 1;
	while(1){
		int32_t index_middle = (index_high + index_low) / 2;
		if(index_high - index_low < 32){
			for(int32_t index = index_low; index <= index_high; ++index){
				if(m->row_idx[index] == i){
					return search_val_at_row_index_coo(m, i, j, index);
				}
			}
		}
		if(m->row_idx[index_middle] == i) {
			return search_val_at_row_index_coo(m, i, j, index_middle);
		}
		else if(m->row_idx[index_middle] > i){
			index_high = index_middle;
		}
		else if(m->row_idx[index_middle] < i){
			index_low = index_middle;
		}
	}			
	return NULL;
}

static double *search_index_csr(U_Matrix *m, int32_t i, int32_t j){
	int32_t row_b = m->row_idx[i];
	int32_t row_e = m->row_idx[i + 1];
	if(row_b == row_e) return NULL;
	
	while(1){
		int32_t index_middle = (row_b + row_e) / 2;
		if((row_e - row_b) < 32){
			for(int32_t index = row_b; index < row_e; ++index){
				if(m->col_idx[index] == j){
					return &m->data[m->elem == ELE_CMPX ? 2 * index : index];
				}
			}
			return NULL;
		}
		if(m->col_idx[index_middle] == j){
			return &m->data[m->elem == ELE_CMPX ? 2 * row_b : row_b];
		}
		else if(m->col_idx[index_middle] > j){
			row_e = index_middle;
		}
		else if(m->col_idx[index_middle] < j){
			row_b = index_middle;
		}
	}
	return NULL;
}

double *u_at(U_Matrix *m, int32_t i, int32_t j){
	UM_ASSERT_BOUNDS(m != NULL && m->data != NULL,
		"matrix or its data pointer is NULL"
	);
	UM_ASSERT_BOUNDS(i < m->rows && j < m->cols,
                     "index (%d, %d) out of bounds for %dx%d matrix",
                     i, j, m->rows, m->cols
    );
    switch (m->storage){
	case S_DENSE:
	case S_VECTOR:
		return &m->data[
			m->elem == ELE_CMPX ? (2 * (i * m->cols + j)) : (i * m->cols + j)
		];
	case S_SPARSE_COO:
	case S_VEC_SPARSE_COO:
		return search_index_coo(m, i, j);
	case S_SPARSE_CSR:
		return search_index_csr(m, i, j);
    }
    
    
    return NULL;
}

U_Matrix u_init(U_Storage storage_type, U_Elem ele_type,
	int32_t rows, int32_t cols
){
	U_Matrix m;
	m.storage = storage_type;
	m.elem = ele_type;
	m.rows = rows;
	m.cols = cols;
	switch (storage_type) {
	case S_DENSE:
	case S_VECTOR:{
		m.nnz = -1;
		m.capacity = rows * cols;
		m.sorted = 1;
		m.row_idx = NULL;
		m.col_idx = NULL;
		
		int32_t alloc_size = rows * cols * (int32_t)sizeof(*m.data);
		switch (ele_type) {
		case ELE_REAL:			
			m.data = malloc((size_t)alloc_size);
			m.data_imag = NULL;
			break;
		case ELE_CMPX:
			m.data = malloc((size_t)alloc_size * 2);
			m.data_imag = NULL;
			break;
		case ELE_CMPX_SoA:
			m.data = malloc((size_t)alloc_size);
			m.data_imag = malloc((size_t)alloc_size);
			UM_ASSERT_MSG_MEMORY(m.data_imag != NULL,
				"failed to allocate %dx%d %s %s",
				rows, cols, u_get_store_type(&m), u_get_ele_type(&m)
			);
			break;
		}
		break;
	}
	case S_SPARSE_COO:
	case S_VEC_SPARSE_COO:
	case S_SPARSE_CSR:{
		m.nnz = 0;
		m.capacity = 9;
		m.sorted = 0;
		int32_t alloc_size = 9 * (int32_t)sizeof(*m.data);
		int32_t idx_alloc_size = 9 * (int32_t)sizeof(*m.row_idx);
		
		switch (ele_type) {
		case ELE_REAL:
			m.row_idx = malloc((size_t)idx_alloc_size);
			m.col_idx = malloc((size_t)idx_alloc_size);
			m.data = malloc((size_t)alloc_size);
			m.data_imag = NULL;
			break;
		case ELE_CMPX:
			m.row_idx = malloc((size_t)idx_alloc_size);
			m.col_idx = malloc((size_t)idx_alloc_size);
			m.data = malloc((size_t)alloc_size * 2);
			m.data_imag = NULL;
			break;
		case ELE_CMPX_SoA:
			m.row_idx = malloc((size_t)idx_alloc_size);
			m.col_idx = malloc((size_t)idx_alloc_size);
			m.data = malloc((size_t)alloc_size);
			m.data_imag = malloc((size_t)alloc_size);
			UM_ASSERT_MSG_MEMORY(m.data_imag != NULL,
				"failed to allocate %dx%d %s %s",
				rows, cols, u_get_store_type(&m), u_get_ele_type(&m)
			);
			break;
		}
		UM_ASSERT_MSG_MEMORY(m.col_idx != NULL || m.row_idx != NULL,
			"failed to allocate %dx%d %s %s",
			rows, cols, u_get_store_type(&m), u_get_ele_type(&m)
		);
		break;
	}
	}
	UM_ASSERT_MSG_MEMORY(m.data != NULL,
		"failed to allocate %dx%d %s %s",
		rows, cols, u_get_store_type(&m), u_get_ele_type(&m)
	);
	
	return m;
}

int u_reserve(U_Matrix *m, int32_t new_capacity){
	if(m->storage == S_DENSE || m->storage == S_VECTOR) return 0;
	
	if(new_capacity <= m->capacity) return 1;
	if(new_capacity > INT32_MAX){
		UM_ASSERT_MSG_MEMORY(new_capacity > INT32_MAX,
			"new container size cannot be biger than INT32_MAX(%d)", INT32_MAX
		);
		return 0;
	}
	
	switch (m->storage){
	case S_DENSE:
    case S_VECTOR:{
    		return 0;
    }
	case S_SPARSE_COO:
	case S_VEC_SPARSE_COO:
	case S_SPARSE_CSR:{
		double *temp = realloc(m->data, 
			(size_t)new_capacity * (m->elem == ELE_CMPX ? 2 : 1)
			* sizeof(*m->data)
		);
		if(!temp) return false;
		m->data = temp;
		if(m->elem == ELE_CMPX_SoA){
			double *temp_imag = realloc(m->data_imag, (size_t)new_capacity
			* sizeof(*m->data_imag)
		);
			if(!temp_imag) return false;
			m->data_imag = temp_imag;
		}
		break;
	}
	}
	m->capacity = new_capacity;
    return 1;
}

void u_free_null(U_Matrix *m){
	UM_ASSERT_NOT_NULL(m);
	free(m->data);
	m->data = NULL;
	if(m->data_imag){
		free (m->data_imag);
		m->data_imag = NULL;
	}
	if(m->row_idx){
		free(m->row_idx);
		m->row_idx = NULL;
	}
	if(m->col_idx){
		free(m->col_idx);
		m->col_idx = NULL;
	}
	
	m->rows = 0;
	m->cols = 0;
	m->nnz = (m->storage == S_DENSE || m->storage == S_VECTOR ? -1 : 0);
	m->capacity = 0;
	m->sorted = 0;
}

U_Matrix u_copy(U_Matrix *m){
	U_Matrix new;
	new.storage = m->storage;
	new.elem = m->elem;
	new.rows = m->rows;
	new.cols = m->cols;
	new.nnz = m->nnz;
	new.capacity = m->capacity;
	new.sorted = m->sorted;
	
	int32_t size = m->capacity;
	double *temp = malloc((size_t)size);
	UM_ASSERT_MSG_MEMORY(temp, "matrix allocation failure while copy");
	memcpy(temp, m->data, (m->elem == ELE_CMPX ? 2 : 1) * (size_t)size);
	UM_ASSERT_MSG_MEMORY(temp[size - 1] == m->data[size - 1],
		"copy failure while matrix copy"
	);
	if(m->data_imag){
		double *temp_imag = malloc((size_t)size);
		UM_ASSERT_MSG_MEMORY(temp_imag, "matrix allocation failure while copy");
		memcpy(temp_imag, m->data_imag, (size_t)size);
		UM_ASSERT_MSG_MEMORY(temp_imag[size - 1] == m->data_imag[size - 1],
			"copy failure while matrix copy"
		);
	} else {new.data_imag = NULL;}
	if(m->row_idx){
		double *temp_row = malloc((size_t)size);
		UM_ASSERT_MSG_MEMORY(temp_row, "matrix allocation failure while copy");
		memcpy(temp_row, m->	row_idx, (size_t)size);
		UM_ASSERT_MSG_MEMORY(temp_row[size - 1] == m->row_idx[size - 1],
			"copy failure while matrix copy"
		);
	} else {new.row_idx = NULL;}
	if(m->col_idx){
		double *temp_col = malloc((size_t)size);
		UM_ASSERT_MSG_MEMORY(temp_col, "matrix allocation failure while copy");
		memcpy(temp_col, m->col_idx, (size_t)size);
		UM_ASSERT_MSG_MEMORY(temp_col[size - 1] == m->col_idx[size - 1],
			"copy failure while matrix copy"
		);
	} else {new.col_idx = NULL;}
	return new;
}

void u_set_val(U_Matrix *m, double val);

void u_set_val_cmpx(U_Matrix *m, double real_val, double imag_val);






/* ========================================================================== */
/* ========================================================================== */
/* ===SMALL TYPES============================================================ */






double *ux_at(U_Matrix_X *m, int32_t i, int32_t j){
	return &m->data[i * m->cols + j];
}

double *ux_at_cmpx(U_Matrix_X_Cmpx *m, int32_t i, int32_t j){
	if(m->data_imag == NULL){
		return &m->data[(i * m->cols + j) * 2];
	}
	else{
		return &m->data[i * m->cols + j];
	}
}

U_Matrix_X ux_init(int32_t rows, int32_t cols){
	U_Matrix_X m;
	m.rows = rows;
	m.cols = cols;
	int32_t size = rows * cols * (int32_t)sizeof(m.data);
	double *temp_data = malloc((size_t)size);
	m.data = temp_data;
	UM_ASSERT_MSG_MEMORY(m.data != NULL,
		"failed to allocate %dx%d, real small matrix",
		rows, cols
	);
	return m;
}

U_Matrix_X_Cmpx ux_init_cmpx(int32_t rows, int32_t cols, int is_SoA){
	U_Matrix_X_Cmpx m;
	m.rows = rows;
	m.cols = cols;
	int32_t size = rows * cols * (int32_t)sizeof(m.data);
	double *temp_data = malloc((is_SoA == 1 ? 1 : 2) * (size_t)size);
	m.data = temp_data;
	UM_ASSERT_MSG_MEMORY(m.data != NULL,
		"failed to allocate %dx%d small matrix",
		rows, cols
	);
	if(is_SoA == 1){
		size_t temp_imag = (size_t)size;
		m.data_imag = malloc(temp_imag);
		UM_ASSERT_MSG_MEMORY(m.data_imag != NULL,
			"failed to allocate %dx%d, real small matrix",
			rows, cols
		);
	} else {
		m.data_imag = NULL;
	}
	return m;
}

void ux_free_null(U_Matrix_X *m){
	UM_ASSERT_NOT_NULL(m);
	free(m->data);
	m->data = NULL;
}

void ux_free_null_cmpx(U_Matrix_X_Cmpx *m){
	UM_ASSERT_NOT_NULL(m);
	free(m->data);
	m->data = NULL;
	if(m->data_imag){
		free(m->data_imag);
		m->data_imag = NULL;
	}
}

U_Matrix_X ux_copy(U_Matrix_X *m){
	U_Matrix_X new;
	new.rows = m->rows;
	new.cols = m->cols;
	
	int32_t size = new.rows * new.cols;
	double *temp = malloc((size_t)size);
	UM_ASSERT_MSG_MEMORY(temp, "matrix allocation failure while copy");
	memcpy(temp, m->data, (size_t)size);
	UM_ASSERT_MSG_MEMORY(temp[size - 1] == m->data[size - 1],
		"copy failure while matrix copy"
	);
	return new;
}

U_Matrix_X_Cmpx ux_copy_cmpx(U_Matrix_X_Cmpx *m){
	U_Matrix_X_Cmpx new;
	new.rows = m->rows;
	new.cols = m->cols;
	
	int32_t size = new.rows * new.cols;
	double *temp = malloc((size_t)size * 2);
	UM_ASSERT_MSG_MEMORY(temp, "matrix allocation failure while copy");
	memcpy(temp, m->data, (size_t)size * 2);
	UM_ASSERT_MSG_MEMORY(temp[size - 1] == m->data[size - 1],
		"copy failure while matrix copy"
	);
	return new;
}
