// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#include "matrix_types.h"
#include "umatrix/error_handling/common.h"
#include "umatrix/um_memory.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int u_grow_for(U_Matrix *m, int64_t needed){
	if(needed <= m->capacity) return 1;
	const int64_t new_cap = um_grow_capacity(m->capacity, needed);
	if(new_cap < 0){
		UM_ASSERT_MSG_MEMORY(0, "int64_t overflow in growing array");
		return 0;
	}
	return u_reserve(m, new_cap);
}

int u_grow(U_Matrix *m){
	if(m->capacity > (int64_t)((double)INT64_MAX / 1.5)){
		return 0;
	}
	// must check if capacity is lower than two because um_grow_capacity
	// accepts at least 2 (growing 1.5x as int)
	// then we have to satisfy size of the U_Matrix min 9 (library assumpton)
	if(m->capacity < 2 && m->capacity >= 0){
		if(0 == u_reserve(m, 9)){
			UM_ASSERT_MSG_MEMORY(0, 
				"fail while icreasing capacity of a matrix");
			return 0;
		}
	} else if(0 == u_grow_for(m, (int64_t)((double)m->capacity * 1.5))){
		return 0;
	};
	
	return 1;
}

static int64_t coo_lower_bound_row(const U_Matrix *m, int32_t i){
    int64_t lo = 0, hi = m->nnz;          /* half-open range [lo, hi) */
    while (lo < hi) {
        const int64_t mid = lo + (hi - lo) / 2;
        if (m->row_idx[mid] < i) lo = mid + 1;
        else                     hi = mid;
    }
    return lo;
}

static double *search_index_coo(const U_Matrix *m, int32_t i, int32_t j){
	for (int64_t k = coo_lower_bound_row(m, i);
			k < m->nnz && m->row_idx[k] == i;
			++k) {
		if (m->col_idx[k] == j)
			return &m->data[m->elem == ELE_CMPX ? 2 * k : k];
    }
	return NULL;
}

static double *search_index_csr(const U_Matrix *m, int32_t i, int32_t j){
	int64_t row_b = m->row_ptr[i];
	int64_t row_e = m->row_ptr[i + 1];
	if(row_b == row_e) return NULL;
	
	while(1){
		int64_t index_middle = row_b + (row_e - row_b) / 2;
		if((row_e - row_b) < 32){
			for(int64_t index = row_b; index < row_e; ++index){
				if(m->col_idx[index] == j){
					return &m->data[m->elem == ELE_CMPX ? 2 * index : index];
				}
			}
			return NULL;
		}
		if(m->col_idx[index_middle] == j){
			return &m->data[index_middle * (m->elem == ELE_CMPX ? 2 : 1)];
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

static double *search_coo_csr_linear(const U_Matrix *m, int32_t i, int32_t j){
	const int64_t step = (m->elem == ELE_CMPX ? 2 : 1);
	if(m->storage == S_SPARSE_CSR){
		for (int64_t index = 0; index < m->nnz; ++index){
			if(m->row_ptr[index] == i && m->col_idx[index] == j){
				return &m->data[index * step];
			}
		}
		return NULL;
	}
	for (int64_t index = 0; index < m->nnz; ++index){
		if(m->row_idx[index] == i && m->col_idx[index] == j){
			return &m->data[index * step];
		}
	}
	return NULL;
}

U_INDEX_ADDRESS u_at(const U_Matrix *m, int32_t i, int32_t j){
	U_INDEX_ADDRESS address;
	address.address = NULL;
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		address.variation_num = -2;
		return address;
	}
	if(m->variation <= 0){
	    UM_ASSERT_MSG_LOGICAL(0,
	        "matrix is not initialized, freed or have a problem"
	    );
	    address.variation_num = -2;
	    return address;
	}
	if(i < 0 || j < 0){
		UM_ASSERT_MSG_LOGICAL(0,
			"matrix search index cannot be negative, given: (%d, %d)",
			i, j
		);
		address.variation_num = -2;
		return address;
	}
	if(m->data == NULL){
		UM_ASSERT_MSG_MEMORY(0,
			"matrix's data pointer is NULL"
		);
		address.variation_num = -2;
		return address;
	}
	if(i >= m->rows || j >= m->cols){
		UM_ASSERT_BOUNDS(0,
		                 "index (%d, %d) out of bounds for %dx%d matrix",
		                 i, j, m->rows, m->cols
		);
		address.variation_num = -2;
		return address;
	}
    
    address.variation_num = m->variation;
    switch (m->storage){
	case S_DENSE:
	case S_VECTOR:{
		const int64_t idx = (int64_t)i * m->cols + j;
		address.address = &m->data[m->elem == ELE_CMPX ? 2 * idx : idx];
		return address;
	}
	case S_SPARSE_COO:
	case S_VEC_SPARSE_COO:
		if(m->sorted == 0){
			address.address = search_coo_csr_linear(m, i, j);
			return address;
		}
		address.address = search_index_coo(m, i, j);
		return address;
	case S_SPARSE_CSR:
		if(m->sorted == 0){
			address.address = search_coo_csr_linear(m, i, j);
			return address;
		}
		address.address = search_index_csr(m, i, j);
		return address;
    }
    return address;
}

int u_init(U_Matrix *m, U_Storage storage_type, U_Elem ele_type,
	int32_t rows, int32_t cols
){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(rows <= 0 || cols <= 0){
		UM_ASSERT_MSG_LOGICAL(0,
			"row and column info cannot be zero or negative. given:(%dx%d)",
			rows, cols
		);
		return 0;
	}
	*m = (U_Matrix){0};
	
	m->variation = -2;
	m->storage = storage_type;
	m->elem = ele_type;
	m->rows = rows;
	m->cols = cols;
	
	switch (storage_type) {
	case S_DENSE:
	case S_VECTOR:{
		const int64_t count = (int64_t)rows * cols;
		m->nnz = -1;
		m->capacity = count;
		m->sorted = 1;
		
		switch (ele_type) {
		case ELE_REAL:
			m->data = um_alloc_array(count, sizeof(*m->data));
			break;
		case ELE_CMPX:
			m->data = um_alloc_array(count, 2 * sizeof(*m->data));
			break;
		case ELE_CMPX_SoA:
			m->data = um_alloc_array(count, sizeof(*m->data));
			m->data_imag = um_alloc_array(count, sizeof(*m->data_imag));
			if(m->data_imag == NULL) goto oom;
			break;
		default:
			UM_ASSERT_MSG_LOGICAL(0, "element type is an unknown type");
			goto fail;
		}
		if(m->data == NULL) goto oom;
		break;
	}
	case S_SPARSE_COO:
	case S_VEC_SPARSE_COO:
	case S_SPARSE_CSR:{
		m->nnz = 0;
		m->capacity = 9;
		m->sorted = 0;
		
		if(storage_type == S_SPARSE_CSR){
			m->row_ptr = um_alloc_array(m->capacity, sizeof(*m->row_ptr));
		} else {
			m->row_idx = um_alloc_array(m->capacity, sizeof(*m->row_idx));
		}
		m->col_idx = um_alloc_array(m->capacity, sizeof(*m->col_idx));
		
		switch (ele_type) {
		case ELE_REAL:
			m->data = um_alloc_array(m->capacity, sizeof(*m->data));
			break;
		case ELE_CMPX:
			m->data = um_alloc_array(m->capacity, 2 * sizeof(*m->data));
			break;
		case ELE_CMPX_SoA:
			m->data = um_alloc_array(m->capacity, sizeof(*m->data));
			m->data_imag = um_alloc_array(m->capacity, sizeof(*m->data_imag));
			if(m->data_imag == NULL) goto oom;
			break;
		default:
			UM_ASSERT_MSG_LOGICAL(0, "element type is an unknown type");
			goto fail;
		}
		if(m->col_idx == NULL || m->row_idx == NULL || m->data == NULL){
			goto oom;
		}
		break;
	}
	default:
		UM_ASSERT_MSG_LOGICAL(0, "storage type is an unknown type");
		goto fail;
	}
	
	m->variation = 1;
	return 1;

oom:
	UM_ASSERT_MSG_MEMORY(0,
		"failed to allocate %dx%d %s %s",
		rows, cols, u_get_store_type(m), u_get_ele_type(m)
	);
fail:
	um_free(m->data);
	um_free(m->data_imag);
	um_free(m->row_idx);
	um_free(m->col_idx);
	m->data = NULL;
	m->data_imag = NULL;
	m->row_idx = NULL;
	m->col_idx = NULL;
	m->variation = -2;
	return 0;
}

int u_reserve(U_Matrix *m, int64_t new_capacity){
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
	if(m->storage == S_DENSE || m->storage == S_VECTOR) return 0;
	
	if(new_capacity < 0){
		UM_ASSERT_MSG_LOGICAL(0,
			"new container size cannot be negative: %lld",
			(long long)new_capacity
		);
		return 0;
	}
	if(new_capacity <= m->capacity) return 1;
	
	switch (m->storage){
	case S_DENSE:
	case S_VECTOR:
		return 0;
	case S_SPARSE_COO:
	case S_VEC_SPARSE_COO:
	case S_SPARSE_CSR:{
		const size_t data_elem_size =
			(m->elem == ELE_CMPX ? 2 : 1) * sizeof(*m->data);
		double *temp = um_realloc_array(m->data, m->capacity, new_capacity,
			data_elem_size
		);
		if(!temp){
			UM_ASSERT_MSG_MEMORY(0, "reserve realloc failed");
			return 0;
		}
		m->data = temp;
		m->variation += 1;

		if(m->storage == S_SPARSE_CSR && m->sorted == 0){
			int64_t *ptr_temp = um_realloc_array(
				m->row_ptr, m->capacity, new_capacity, sizeof(*m->row_ptr)
			);
			if(!ptr_temp){
				UM_ASSERT_MSG_MEMORY(0, "reserve realloc failed");
				return 0;
			}
			m->row_ptr = ptr_temp;
		} else if(m->storage != S_SPARSE_CSR){
			int32_t *row_temp = um_realloc_array(
				m->row_idx, m->capacity, new_capacity, sizeof(*m->row_idx)
			);
			if(!row_temp){
				UM_ASSERT_MSG_MEMORY(0, "reserve realloc failed");
				return 0;		
			}
			m->row_idx = row_temp;
		}

		int32_t *col_temp = um_realloc_array(
			m->col_idx, m->capacity, new_capacity, sizeof(*m->col_idx)
		);
		if(!col_temp){
			UM_ASSERT_MSG_MEMORY(0, "reserve realloc failed");
			return 0;		
		}
		m->col_idx = col_temp;

		if(m->elem == ELE_CMPX_SoA){
			double *temp_imag = um_realloc_array(
				m->data_imag, m->capacity, new_capacity, sizeof(*m->data_imag)
			);
			if(!temp_imag){
				UM_ASSERT_MSG_MEMORY(0, "reserve realloc failed");
				return 0;		
			}
			m->data_imag = temp_imag;
		}
		break;
	}
	}
	m->capacity = new_capacity;
	m->variation += 1;
	return 1;
}

int u_free_null(U_Matrix *m){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation == -1){
		UM_ASSERT_MSG_MEMORY(0,
			"matrix is not null, however variation is -1(default null value)"
		);
		return 0;
	}
	
	um_free(m->data);
	m->data = NULL;
	if(m->data_imag){
		um_free(m->data_imag);
		m->data_imag = NULL;
	}
	if(m->row_idx){
		um_free(m->row_idx);
		m->row_idx = NULL;
	}
	if(m->col_idx){
		um_free(m->col_idx);
		m->col_idx = NULL;
	}
	
	m->rows = 0;
	m->cols = 0;
	m->nnz = (m->storage == S_DENSE || m->storage == S_VECTOR ? -1 : 0);
	m->capacity = 0;
	m->sorted = 0;
	m->variation = -1;
	
	return 1;
}

int u_set_reusable(U_Matrix *m, U_Storage storage_type, U_Elem ele_type,
	int32_t rows, int32_t cols
){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation != -1 && 0 == u_free_null(m)){
		return 0;
	}
	*m = (U_Matrix){0};
	if(0 == u_init(m, storage_type, ele_type, rows, cols)){
		return 0;
	}
	return 1;
}

int u_copy(const U_Matrix *m, U_Matrix *out){
	if(m == NULL || out == NULL){
		UM_ASSERT_NOT_NULL(m);
		UM_ASSERT_NOT_NULL(out);
		return 0;
	}
	if(m == out){
		UM_ASSERT_MSG_LOGICAL(m != out, 
			"matrix cannot be copied into itself"
		);
		return 0;
	}
	if(m->variation <= 0){
	    UM_ASSERT_MSG_LOGICAL(0,
	        "matrix is not initialized, freed or have a problem"
	    );
	    return 0;
	}
	const int is_dense = (m->storage == S_DENSE || m->storage == S_VECTOR);
	const int64_t vals_per_elem = (m->elem == ELE_CMPX ? 2 : 1);
	const int64_t used = is_dense ? m->capacity : m->nnz;

	if(used < 0 || used > m->capacity){
		UM_ASSERT_MSG_LOGICAL(0,
			"inconsistent matrix: nnz %lld, capacity %lld",
			(long long)m->nnz, (long long)m->capacity
		);
		return 0;
	}

	*out = *m;
	out->data = NULL;
	out->data_imag = NULL;
	out->row_idx = NULL;
	out->col_idx = NULL;
	
	out->data = um_dup_array(m->data, m->capacity, NULL,
		used, (size_t)vals_per_elem * sizeof(*m->data));
	int ok = (out->data != NULL);

	if(ok && m->data_imag != NULL){
		out->data_imag = um_dup_array(m->data_imag, m->capacity,
			NULL, used, sizeof(*m->data_imag));
		ok = (out->data_imag != NULL);
	}
	if(ok && m->row_idx != NULL){
		if(m->storage == S_SPARSE_CSR && m->sorted != 0){
			const int64_t n_ptr = (int64_t)m->rows + 1;
			out->row_ptr = um_dup_array(m->row_ptr, n_ptr, NULL, n_ptr,
				sizeof(*m->row_ptr)
			);
			ok = (out->row_ptr != NULL);
		} else if(m->storage == S_SPARSE_CSR){
			out->row_ptr = um_dup_array(m->row_ptr, m->capacity, NULL, used,
				sizeof(*m->row_ptr));
			ok = (out->row_ptr != NULL);
		} else {
			out->row_idx = um_dup_array(m->row_idx, m->capacity, NULL, used,
				sizeof(*m->row_idx));
			ok = (out->row_idx != NULL);
		}
	}
	if(ok && m->col_idx != NULL){
		out->col_idx = um_dup_array(m->col_idx, m->capacity, NULL, used,
			sizeof(*m->col_idx));
		ok = (out->col_idx != NULL);
	}

	if(!ok){
		UM_ASSERT_MSG_MEMORY(0, 
			"failed to copy %dx%d %s %s",
			m->rows, m->cols, u_get_store_type(m), u_get_ele_type(m)
		);
		u_free_null(out);
		return 0;
	}
	
	out->variation = 1;
	return 1;
}

int u_set_val(U_Matrix *m, int32_t i, int32_t j,
    double val
){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation < 1){
		UM_ASSERT_MSG_LOGICAL(0, "variation < 1");
		return 0;
	}
	if((i < 0) || (j < 0) || (i >= m->rows) || (j >= m->cols)){
		UM_ASSERT_BOUNDS(0,
			"indices are negative or bigger than matrix (%d,%d) in (%d, %d)",
			i, j, m->rows, m->cols
		);
		return 0;
	}
	switch(m->storage){
    case S_DENSE:
    case S_VECTOR:{
    		switch(m->elem){
    		case ELE_REAL:{
    			m->data[(int64_t)i * m->cols + j] = val;
    			break;
    		}
    		case ELE_CMPX_SoA:{
    			m->data[(int64_t)i * m->cols + j] = val;
    			m->data_imag[(int64_t)i * m->cols + j] = 0.0;
    			break;
    		}
    		case ELE_CMPX:{
    			m->data[2 * ((int64_t)i * m->cols + j)] = val;
    			m->data[2 * ((int64_t)i * m->cols + j) + 1] = 0.0;
    			break;
    		}
    		}
    		break;
    }
    case S_SPARSE_COO:
    case S_VEC_SPARSE_COO:{
    		switch (m->elem) {
        case ELE_REAL:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_idx[index] = i;
        		m->col_idx[index] = j;
        		m->data[index] = val;
        		break;
        }
        case ELE_CMPX:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_idx[index] = i;
        		m->col_idx[index] = j;
        		m->data[2 * index] = val;
        		m->data[2 * index + 1] = 0.0;
        		break;
        }
        case ELE_CMPX_SoA:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_idx[index] = i;
        		m->col_idx[index] = j;
        		m->data[index] = val;
        		m->data_imag[index] = 0.0;
        		break;
        }
        }
        break;
    }
    case S_SPARSE_CSR:{
    		if(m->sorted == 1){
    			UM_ASSERT_MSG_LOGICAL(0,
    				"cannot set_val for signed CSR matrix (sorted CSR)"
    			);
    			return 0;
    		}
    		switch (m->elem) {
        case ELE_REAL:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_ptr[index] = i;
        		m->col_idx[index] = j;
        		m->data[index] = val;
        		break;
        }
        case ELE_CMPX:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_ptr[index] = i;
        		m->col_idx[index] = j;
        		m->data[2 * index] = val;
        		m->data[2 * index + 1] = 0.0;
        		break;
        }
        case ELE_CMPX_SoA:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_ptr[index] = i;
        		m->col_idx[index] = j;
        		m->data[index] = val;
        		m->data_imag[index] = 0.0;
        		break;
        }
        }
        break;
    }
    }
    m->variation += 1;
    return 1;
}

int u_set_val_cmpx(U_Matrix *m, int32_t i, int32_t j,
    double real_val, double imag_val
){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(m->variation < 1){
		UM_ASSERT_MSG_LOGICAL(0, "variation < 1");
		return 0;
	}
	if((i < 0) || (j < 0) || (i >= m->rows) || (j >= m->cols)){
		UM_ASSERT_BOUNDS(0,
			"indices are negative or bigger than matrix (%d,%d) in (%d, %d)",
			i, j, m->rows, m->cols
		);
		return 0;
	}
	switch(m->storage){
    case S_DENSE:
    case S_VECTOR:{
    		switch(m->elem){
    		case ELE_REAL:{
    			UM_ASSERT_MSG_LOGICAL(0, 
    				"cannot set cmpx val for a real element matrix, try converting"
    			);
    			return 0;
    		}
    		case ELE_CMPX_SoA:{
    			m->data[(int64_t)i * m->cols + j] = real_val;
    			m->data_imag[(int64_t)i * m->cols + j] = imag_val;
    			break;
    		}
    		case ELE_CMPX:{
    			m->data[2 * ((int64_t)i * m->cols + j)] = real_val;
    			m->data[2 * ((int64_t)i * m->cols + j) + 1] = imag_val;
    			break;
    		}
    		}
    		break;
    }
    case S_SPARSE_COO:
    case S_VEC_SPARSE_COO:{
    		switch (m->elem) {
        case ELE_REAL:{
    			UM_ASSERT_MSG_LOGICAL(0, 
    				"cannot set cmpx val for a real element matrix, try converting"
    			);
    			return 0;
    		}
        case ELE_CMPX:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_idx[index] = i;
        		m->col_idx[index] = j;
        		m->data[2 * index] = real_val;
        		m->data[2 * index + 1] = imag_val;
        		break;
        }
        case ELE_CMPX_SoA:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_idx[index] = i;
        		m->col_idx[index] = j;
        		m->data[index] = real_val;
        		m->data_imag[index] = imag_val;
        		break;
        }
        }
        break;
    }
    case S_SPARSE_CSR:{
    		if(m->sorted == 1){
    			UM_ASSERT_MSG_LOGICAL(0,
    				"cannot set_val for signed CSR matrix (sorted CSR)"
    			);
    			return 0;
    		}
    		switch (m->elem) {
        case ELE_REAL:{
    			UM_ASSERT_MSG_LOGICAL(0, 
    				"cannot set cmpx val for a real element matrix, try converting"
    			);
    			return 0;
    		}
        case ELE_CMPX:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_ptr[index] = i;
        		m->col_idx[index] = j;
        		m->data[2 * index] = real_val;
        		m->data[2 * index + 1] = imag_val;
        		break;
        }
        case ELE_CMPX_SoA:{
        		if(m->capacity == m->nnz && 0 == u_grow(m)){
        			if(0 == u_grow_for(m, m->nnz + 1)){
        				UM_ASSERT_MSG_MEMORY(0,
		    				"fail while growing array for set_val"
		    			);
		    			return 0;
        			}
        			
        		}
        		int64_t index = (m->nnz)++;
        		m->sorted = 0;
        		m->row_ptr[index] = i;
        		m->col_idx[index] = j;
        		m->data[index] = real_val;
        		m->data_imag[index] = imag_val;
        		break;
        }
        }
        break;
    }
    }
    m->variation += 1;
    return 1;
}

int u_convert_to_cmpx(U_Matrix *m, int isSoA);

int u_convert_matrix_type(U_Matrix *m, U_Storage store_new, U_Elem ele_new);

int u_sort(U_Matrix *m);

int u_unsort(U_Matrix *m);





/* ========================================================================== */
/* ========================================================================== */
/* ===|Small Types|========================================================== */
/* ========================================================================== */
/* ========================================================================== */






double *ux_at(U_Matrix_X *m, int32_t i, int32_t j){
	return &m->data[(int64_t)i * m->cols + j];
}

double *ux_at_cmpx(U_Matrix_X_Cmpx *m, int32_t i, int32_t j){
	const int64_t idx = (int64_t)i * m->cols + j;
	if(m->data_imag == NULL){
		return &m->data[2 * idx];
	}
	else{
		return &m->data[idx];
	}
}

int ux_init(U_Matrix_X *m, int32_t rows, int32_t cols){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	*m = (U_Matrix_X){0};
	if(rows <= 0 || cols <= 0){
		UM_ASSERT_MSG_LOGICAL(0,
			"row and column info cannot be zero or negative. given:(%dx%d)",
			rows, cols
		);
		return 0;
	}
	const int64_t count = (int64_t)rows * cols;
	m->data = um_alloc_array(count, sizeof(*m->data));
	if(m->data == NULL){
		UM_ASSERT_MSG_MEMORY(0,
			"failed to allocate %dx%d, real small matrix",
			rows, cols
		);
		return 0;
	}
	m->rows = rows;
	m->cols = cols;
	return 1;
}

int ux_init_cmpx(U_Matrix_X_Cmpx *m, int32_t rows, int32_t cols, int is_SoA){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	*m = (U_Matrix_X_Cmpx){0};
	if(rows <= 0 || cols <= 0){
		UM_ASSERT_MSG_LOGICAL(0,
			"row and column info cannot be zero or negative. given:(%dx%d)",
			rows, cols
		);
		return 0;
	}
	const int64_t count = (int64_t)rows * cols;
	m->data = um_alloc_array(
		count, (is_SoA == 1 ? 1 : 2) * sizeof(*m->data)
	);
	if(m->data == NULL){
		UM_ASSERT_MSG_MEMORY(0,
			"failed to allocate %dx%d small matrix",
			rows, cols
		);
		return 0;
	}
	if(is_SoA == 1){
		m->data_imag = um_alloc_array(count, sizeof(*m->data_imag));
		if(m->data_imag == NULL){
			um_free(m->data);
			m->data = NULL;
			UM_ASSERT_MSG_MEMORY(0,
				"failed to allocate %dx%d, complex SoA small matrix",
				rows, cols
			);
			return 0;
		}
	}
	m->rows = rows;
	m->cols = cols;
	return 1;
}

int ux_free_null(U_Matrix_X *m){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	um_free(m->data);
	m->data = NULL;
	return 1;
}

int ux_free_null_cmpx(U_Matrix_X_Cmpx *m){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	um_free(m->data);
	m->data = NULL;
	um_free(m->data_imag);
	m->data_imag = NULL;
	return 1;
}

int ux_copy(const U_Matrix_X *m, U_Matrix_X *out){
	if(m == NULL || out == NULL){
		UM_ASSERT_NOT_NULL(m);
		UM_ASSERT_NOT_NULL(out);
		return 0;
	}
	if(m->data == NULL){
		UM_ASSERT_NOT_NULL(m->data);
		return 0;
	}
	if(m->rows <= 0 || m->cols <= 0){
		UM_ASSERT_MSG_LOGICAL(0,
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	if(m == out){
		UM_ASSERT_MSG_LOGICAL(0, "matrix cannot be copied into itself");
		return 0;
	}
	*out = (U_Matrix_X){0};

	const int64_t count = (int64_t)m->rows * m->cols;
	out->data = um_dup_array(m->data, count, NULL, count,
		sizeof(*m->data));
	if(out->data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to copy %dx%d small matrix",
			m->rows, m->cols
		);
		return 0;
	}
	out->rows = m->rows;
	out->cols = m->cols;
	return 1;
}

int ux_copy_cmpx(const U_Matrix_X_Cmpx *m, U_Matrix_X_Cmpx *out){
	if(m == NULL || out == NULL){
		UM_ASSERT_NOT_NULL(m);
		UM_ASSERT_NOT_NULL(out);
		return 0;
	}
	if(m->data == NULL){
		UM_ASSERT_NOT_NULL(m->data);
		return 0;
	}
	if(m->rows <= 0 || m->cols <= 0){
		UM_ASSERT_MSG_LOGICAL(0,
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	if(m == out){
		UM_ASSERT_MSG_LOGICAL(0, "matrix cannot be copied into itself");
		return 0;
	}
	*out = (U_Matrix_X_Cmpx){0};

	const int64_t count = (int64_t)m->rows * m->cols;
	const int is_soa = (m->data_imag != NULL);
	const int64_t n_data = is_soa ? count : 2 * count;

	out->data = um_dup_array(m->data, n_data, NULL, n_data,
		sizeof(*m->data));
	if(out->data != NULL && is_soa){
		out->data_imag = um_dup_array(m->data_imag, count, NULL, count,
			sizeof(*m->data_imag));
		if(out->data_imag == NULL){
			um_free(out->data);
			out->data = NULL;
		}
	}
	if(out->data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to copy %dx%d complex small matrix",
			m->rows, m->cols
		);
		return 0;
	}
	out->rows = m->rows;
	out->cols = m->cols;
	return 1;
}

int ux_set_val(U_Matrix_X *m, int32_t i, int32_t j, double val){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if((i < 0) || (j < 0) || (i >= m->rows) || (j >= m->cols)){
		UM_ASSERT_BOUNDS(0,
			"indices are negative or bigger than matrix (%d,%d) in (%d, %d)",
			i, j, m->rows, m->cols
		);
		return 0;
	}
	m->data[(int64_t)i * m->cols + j] = val;
	return 1;
}

int ux_set_val_cmpx(U_Matrix_X_Cmpx *m, int32_t i, int32_t j,
    double real_val, double imag_val
){
	if(m == NULL){
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if((i < 0) || (j < 0) || (i >= m->rows) || (j >= m->cols)){
		UM_ASSERT_BOUNDS(0,
			"indices are negative or bigger than matrix (%d,%d) in (%d, %d)",
			i, j, m->rows, m->cols
		);
		return 0;
	}
	if(m->data_imag == NULL){
		m->data[2 * ((int64_t)i * m->cols + j)] = real_val;
		m->data[2 * ((int64_t)i * m->cols + j) + 1] = imag_val;
		return 1;
	}
	m->data[(int64_t)i * m->cols + j] = real_val;
	m->data_imag[(int64_t)i * m->cols + j] = imag_val;
	return 1;
}

int ux_convert_to_cmpx(U_Matrix_X *m, U_Matrix_X_Cmpx *m_cmpx, int isSoA);






/* ========================================================================== */
/* ========================================================================== */
/* ===|Container Type For Small Matrices|==================================== */
/* ========================================================================== */
/* ========================================================================== */






double *uxc_at(UX_Container *cont, int64_t matrix_num, int32_t i, int32_t j){
	double *data_addr = cont->matrices[matrix_num].data;
	return &data_addr[(int64_t)i * cont->matrices[matrix_num].cols + j];
}

double *uxc_at_cmpx(UX_Container_Cmpx *cont, int64_t matrix_num,
	int32_t i, int32_t j
){
	U_Matrix_X_Cmpx *matr = &cont->matrices[matrix_num];
	double *data_addr = cont->matrices[matrix_num].data;
	if(cont->data_imag == NULL){
		return &data_addr[2 * ((int64_t)i * matr->cols + j)];
	}
	return &data_addr[(int64_t)i * matr->cols + j];
}

int uxc_init(UX_Container *cont, int32_t rows, int32_t cols){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	if(rows <= 0 || cols <= 0){
		UM_ASSERT_MSG_LOGICAL(0, 
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	*cont = (UX_Container){0};
	U_Matrix_X *temp_matr = um_alloc_array(1, sizeof(U_Matrix_X));
	if(temp_matr == NULL){
		UM_ASSERT_MSG_MEMORY(0, "error while allocating container matrices");
		return 0;
	}
	
	const int64_t size = (int64_t)rows * cols;
	double *data_temp = um_alloc_array(size, sizeof(double));
	if(data_temp == NULL){
		um_free(temp_matr);
		UM_ASSERT_MSG_MEMORY(0, "error while allocating container data");
		return 0;
	}
	temp_matr[0] = (U_Matrix_X){
		.rows = rows, .cols = cols, .data = data_temp
	};
	*cont = (UX_Container){
		.matrices = temp_matr,
		.data = data_temp,
		.matrix_num = 1,
		.total_data_num = size,
	};
	return 1;
}

int uxc_init_cmpx(
    UX_Container_Cmpx *cont, int32_t rows, int32_t cols, int is_SoA
){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	if(rows <= 0 || cols <= 0){
		UM_ASSERT_BOUNDS(0,
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	*cont = (UX_Container_Cmpx){0};
	if(is_SoA != 0 && is_SoA != 1){
		UM_ASSERT_MSG_LOGICAL(0, 
			"is_SoA must be 0 or 1"
		);
		return 0;
	}
	U_Matrix_X_Cmpx *temp_matr = um_alloc_array(1, sizeof(U_Matrix_X_Cmpx));
	if(temp_matr == NULL){
		UM_ASSERT_MSG_MEMORY(0, "error while allocating container matrices");
		return 0;
	}
	
	const int64_t size = (int64_t)rows * cols;
	double *data_temp = um_alloc_array(
		size, (is_SoA == 1 ? 1 : 2) * sizeof(double)
	);
	if(data_temp == NULL){
		um_free(temp_matr);
		UM_ASSERT_MSG_MEMORY(0, "error while allocating container data");
		return 0;
	}
	
	double *temp_imag = NULL;
	if(is_SoA == 1){
		temp_imag = um_alloc_array(size, sizeof(double));
		if(temp_imag == NULL){
			um_free(data_temp);
			um_free(temp_matr);
			UM_ASSERT_MSG_MEMORY(0, "error while allocating container data");
			return 0;
		}
	}
	temp_matr[0] = (U_Matrix_X_Cmpx){
		.rows = rows, .cols = cols, .data = data_temp, .data_imag = temp_imag
	};
	*cont = (UX_Container_Cmpx){
		.matrices = temp_matr,
		.data = data_temp,
		.data_imag = temp_imag,
		.matrix_num = 1,
		.total_data_num = size,
	};
	return 1;
}

int uxc_free_null(UX_Container *cont){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	um_free(cont->matrices);
	um_free(cont->data);
	*cont = (UX_Container){0};
	return 1;
}

int uxc_free_null_cmpx(UX_Container_Cmpx *cont){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	um_free(cont->matrices);
	um_free(cont->data);
	um_free(cont->data_imag);
	*cont = (UX_Container_Cmpx){0};
	return 1;
}

int uxc_copy(const UX_Container *cont, UX_Container *out){
	if(cont == NULL || out == NULL){
		UM_ASSERT_NOT_NULL(cont);
		UM_ASSERT_NOT_NULL(out);
		return 0;
	}
	if(cont == out){
		UM_ASSERT_MSG_LOGICAL(0, "container cannot be copied into itself");
		return 0;
	}
	if(cont->data == NULL || cont->matrices == NULL){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		return 0;
	}
	
	*out = (UX_Container){0};
	out->matrix_num = cont->matrix_num;
	
	out->matrices = um_dup_array(cont->matrices, cont->matrix_num,
		NULL, cont->matrix_num, sizeof(U_Matrix_X));
	if(out->matrices == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to copy container");
		uxc_free_null(out);
		return 0;
	}
	
	int64_t size = 0;
	for(int64_t i = 0; i < cont->matrix_num; ++i){
		size += (int64_t)cont->matrices[i].rows * cont->matrices[i].cols;
	}
	out->total_data_num = size;
	out->data = um_dup_array(cont->data, size, NULL, size,
		sizeof(double));
	if(out->data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to copy container");
		uxc_free_null(out);
		return 0;
	}
	int64_t cursor = 0;
	for(int64_t i = 0; i < out->matrix_num; ++i){
		out->matrices[i].data = &out->data[cursor];
		cursor += (int64_t)out->matrices[i].rows * out->matrices[i].cols;
	}
	
	return 1;
}

int uxc_copy_cmpx(const UX_Container_Cmpx *cont, UX_Container_Cmpx *out){
	if(cont == NULL || out == NULL){
		UM_ASSERT_NOT_NULL(cont);
		UM_ASSERT_NOT_NULL(out);
		return 0;
	}
	if(cont == out){
		UM_ASSERT_MSG_LOGICAL(0, "container cannot be copied into itself");
		return 0;
	}
	if(cont->data == NULL || cont->matrices == NULL){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		return 0;
	}
	
	*out = (UX_Container_Cmpx){0};
	out->matrix_num = cont->matrix_num;
	
	out->matrices = um_dup_array(
		cont->matrices, cont->matrix_num, NULL, cont->matrix_num,
		sizeof(U_Matrix_X_Cmpx));
	if(out->matrices == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to copy container");
		uxc_free_null_cmpx(out);
		return 0;
	}
	
	int64_t size = 0;
	for(int64_t i = 0; i < cont->matrix_num; ++i){
		size += (int64_t)cont->matrices[i].rows * cont->matrices[i].cols;
	}
	out->total_data_num = size;
	if(cont->data_imag == NULL){
		size *= 2;
	}
	out->data = um_dup_array(cont->data, size, NULL, size, sizeof(double));
	if(out->data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to copy container");
		uxc_free_null_cmpx(out);
		return 0;
	}
	if(cont->data_imag != NULL){
		out->data_imag = um_dup_array(cont->data_imag, size, NULL, size,
			sizeof(double));
		if(out->data_imag == NULL){
			UM_ASSERT_MSG_MEMORY(0, "failed to copy container");
			uxc_free_null_cmpx(out);
			return 0;
		}
	}
	
	int64_t cursor = 0;
	for(int64_t i = 0; i < out->matrix_num; ++i){
		out->matrices[i].data = &out->data[cursor];
		int64_t soa = out->data_imag == NULL ? 2 : 1;
		cursor += (int64_t)out->matrices[i].rows * out->matrices[i].cols * soa;
	}
	cursor = 0;
	if(out->data_imag != NULL){
		for(int64_t i = 0; i < out->matrix_num; ++i){
			out->matrices[i].data_imag = &out->data_imag[cursor];
			cursor += (int64_t)out->matrices[i].rows * out->matrices[i].cols;
		}
	}
	
	
	return 1;
}

int uxc_set_val(UX_Container *cont, int64_t matrix, int32_t i, int32_t j,
	double val
){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	if(cont->data == NULL || cont->matrices == NULL){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		return 0;
	}
	if(matrix < 0){
		UM_ASSERT_MSG_LOGICAL(0, "container matrix num cannot be negative");
		return 0;
	}
	if(i < 0 || j < 0){
		UM_ASSERT_BOUNDS(0, "matrix index cannot be negative");
		return 0;
	}
	if(matrix > (cont->matrix_num - 1)){
		UM_ASSERT_MSG_LOGICAL(0, "container does not have that much matrix");
		return 0;
	}
	if(i >= cont->matrices[matrix].rows || j >= cont->matrices[matrix].cols){
		UM_ASSERT_BOUNDS(0, "given indice out of bounds of matrix");
		return 0;
	}
	cont->matrices[matrix].data[(int64_t)i * cont->matrices[matrix].cols + j] 
		= val;
	
	return 1;
}

int uxc_set_val_cmpx(UX_Container_Cmpx *cont, int64_t matrix, int32_t i, int32_t j,
    double real_val, double imag_val
){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	if(cont->data == NULL || cont->matrices == NULL){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		return 0;
	}
	if(matrix < 0){
		UM_ASSERT_MSG_LOGICAL(0, "container matrix num cannot be negative");
		return 0;
	}
	if(i < 0 || j < 0){
		UM_ASSERT_BOUNDS(0, "matrix index cannot be negative");
		return 0;
	}
	if(matrix > (cont->matrix_num - 1)){
		UM_ASSERT_MSG_LOGICAL(0, "container does not have that much matrix");
		return 0;
	}
	if(i >= cont->matrices[matrix].rows || j >= cont->matrices[matrix].cols){
		UM_ASSERT_BOUNDS(0, "given indice out of bounds of matrix");
		return 0;
	}
	int64_t index = ((int64_t)i * cont->matrices[matrix].cols + j) 
						* (cont->data_imag == NULL ? 2 : 1);
	
	cont->matrices[matrix].data[index] = real_val;
	
	if(cont->data_imag == NULL){
		cont->matrices[matrix].data[index + 1] = imag_val;
	} else {
		cont->matrices[matrix].data_imag[index] = imag_val;
	}
	
	return 1;
}

int uxc_set_matrix(UX_Container *cont, int32_t rows, int32_t cols){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	if(cont->data == NULL || cont->matrices == NULL){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		return 0;
	}
	if(rows <= 0 || cols <= 0){
		UM_ASSERT_BOUNDS(0, 
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	
	const int64_t count = (int64_t)rows * cols;
	const int64_t old_total = cont->total_data_num;
	
	/* old buffers stay valid in the container if a reallocation fails */
	U_Matrix_X *new_matrices = um_realloc_array(cont->matrices,
		cont->matrix_num, cont->matrix_num + 1, sizeof(U_Matrix_X));
	if(new_matrices == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container matrices");
		return 0;
	}
	cont->matrices = new_matrices;
	
	double *new_data = um_realloc_array(cont->data,
		old_total, old_total + count, sizeof(double));
	if(new_data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container data");
		return 0;
	}
	cont->data = new_data;
	
	int64_t datasize = 0;
	for(int64_t i = 0; i < cont->matrix_num;  ++i){
		cont->matrices[i].data = &cont->data[datasize];
		datasize += (int64_t)cont->matrices[i].rows * cont->matrices[i].cols;
	}
	cont->matrices[cont->matrix_num] = (U_Matrix_X){
		.rows = rows, .cols = cols, .data = &cont->data[old_total]
	};
	
	cont->matrix_num += 1;
	cont->total_data_num += count;
	return 1;
}

int uxc_set_matrix_cmpx(UX_Container_Cmpx *cont, int32_t rows, int32_t cols){
	if(cont == NULL){
		UM_ASSERT_NOT_NULL(cont);
		return 0;
	}
	if(rows <= 0 || cols <= 0){
		UM_ASSERT_BOUNDS(0,
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	if(cont->data == NULL || cont->matrices){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		return 0;
	}
	
	const int64_t count = (int64_t)rows * cols;
	const int64_t old_total = cont->total_data_num;
	const int64_t soa = cont->data_imag == NULL ? 2 : 1;
	
	/* old buffers stay valid in the container if a reallocation fails */
	U_Matrix_X_Cmpx *new_matrices = um_realloc_array(cont->matrices,
		cont->matrix_num, cont->matrix_num + 1, sizeof(U_Matrix_X_Cmpx));
	if(new_matrices == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container matrices");
		return 0;
	}
	cont->matrices = new_matrices;
	
	double *new_data = um_realloc_array(cont->data,
		old_total * soa, (old_total + count) * soa, sizeof(double));
	if(new_data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container data");
		return 0;
	}
	cont->data = new_data;
	
	int64_t datasize = 0;
	for(int64_t i = 0; i < cont->matrix_num;  ++i){
		cont->matrices[i].data = &cont->data[datasize * soa];
		datasize += (int64_t)cont->matrices[i].rows * cont->matrices[i].cols;
	}
	
	if(cont->data_imag != NULL){
		double *new_imag = um_realloc_array(cont->data_imag,
			old_total, old_total + count, sizeof(double));
		if(new_imag == NULL){
			UM_ASSERT_MSG_MEMORY(0, "failed to grow container imag data");
			return 0;
		}
		cont->data_imag = new_imag;
		
		datasize = 0;
		for(int64_t i = 0; i < cont->matrix_num;  ++i){
			cont->matrices[i].data_imag = &cont->data_imag[datasize];
			datasize += (int64_t)cont->matrices[i].rows
							* cont->matrices[i].cols;
		}
	}
	cont->matrices[cont->matrix_num] = (U_Matrix_X_Cmpx){
		.rows = rows, .cols = cols,
		.data = &cont->data[old_total * soa],
		.data_imag = cont->data_imag == NULL
			? NULL : &cont->data_imag[old_total]
	};
	
	cont->matrix_num += 1;
	cont->total_data_num += count;
	return 1;
}

int uxc_add_matrix(UX_Container *cont, U_Matrix_X *m){
	if(cont == NULL || m == NULL){
		UM_ASSERT_NOT_NULL(cont);
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(cont->data == NULL || cont->matrices == NULL || m->data == NULL){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		UM_ASSERT_NOT_NULL(m->data);
		return 0;
	}
	if(m->rows <= 0 || m->cols <= 0){
		UM_ASSERT_BOUNDS(0,
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	
	const int64_t matr_size = (int64_t)m->rows * m->cols;
	const int64_t old_total = cont->total_data_num;
	
	/* old buffers stay valid in the container if a reallocation fails */
	U_Matrix_X *new_matrices = um_realloc_array(cont->matrices,
		cont->matrix_num, cont->matrix_num + 1, sizeof(U_Matrix_X));
	if(new_matrices == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container matrices");
		return 0;
	}
	cont->matrices = new_matrices;
	
	double *new_data = um_realloc_array(cont->data,
		old_total, old_total + matr_size, sizeof(double));
	if(new_data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container data");
		return 0;
	}
	cont->data = new_data;
	
	int64_t datasize = 0;
	for(int64_t i = 0; i < cont->matrix_num; ++i){
		cont->matrices[i].data = &cont->data[datasize];
		datasize += (int64_t)cont->matrices[i].rows * cont->matrices[i].cols;
	}
	
	if(um_dup_array(m->data, matr_size, &cont->data[old_total],
		matr_size, sizeof(double)) == NULL){
		return 0;
	}
	cont->matrices[cont->matrix_num] = (U_Matrix_X){
		.rows = m->rows, .cols = m->cols, .data = &cont->data[old_total]
	};
	cont->matrix_num += 1;
	cont->total_data_num += matr_size;
	
	return 1;
}

int uxc_add_matrix_cmpx(UX_Container_Cmpx *cont, U_Matrix_X_Cmpx *m){
	if(cont == NULL || m == NULL){
		UM_ASSERT_NOT_NULL(cont);
		UM_ASSERT_NOT_NULL(m);
		return 0;
	}
	if(cont->data == NULL || cont->matrices == NULL || m->data == NULL){
		UM_ASSERT_NOT_NULL(cont->data);
		UM_ASSERT_NOT_NULL(cont->matrices);
		UM_ASSERT_NOT_NULL(m->data);
		return 0;
	}
	if(m->rows <= 0 || m->cols <= 0){
		UM_ASSERT_BOUNDS(0,
			"rows or cols of a matrix cannot be zero or negative");
		return 0;
	}
	
	const int64_t count = (int64_t)m->rows * m->cols;
	const int64_t old_total = cont->total_data_num;
	const int64_t soa = cont->data_imag == NULL ? 2 : 1;
	
	/* old buffers stay valid in the container if a reallocation fails */
	U_Matrix_X_Cmpx *new_matrices = um_realloc_array(cont->matrices,
		cont->matrix_num, cont->matrix_num + 1, sizeof(U_Matrix_X_Cmpx));
	if(new_matrices == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container matrices");
		return 0;
	}
	cont->matrices = new_matrices;
	
	double *new_data = um_realloc_array(cont->data,
		old_total * soa, (old_total + count) * soa, sizeof(double));
	if(new_data == NULL){
		UM_ASSERT_MSG_MEMORY(0, "failed to grow container data");
		return 0;
	}
	cont->data = new_data;
	
	int64_t datasize = 0;
	for(int64_t i = 0; i < cont->matrix_num; ++i){
		cont->matrices[i].data = &cont->data[datasize * soa];
		datasize += (int64_t)cont->matrices[i].rows * cont->matrices[i].cols;
	}
	
	if(cont->data_imag != NULL){
		double *new_imag = um_realloc_array(cont->data_imag,
			old_total, old_total + count, sizeof(double));
		if(new_imag == NULL){
			UM_ASSERT_MSG_MEMORY(0, "failed to grow container imag data");
			return 0;
		}
		cont->data_imag = new_imag;
		
		datasize = 0;
		for(int64_t i = 0; i < cont->matrix_num; ++i){
			cont->matrices[i].data_imag = &cont->data_imag[datasize];
			datasize += (int64_t)cont->matrices[i].rows
							* cont->matrices[i].cols;
		}
	}
	
	if(cont->data_imag == NULL && m->data_imag == NULL){
		if(um_dup_array(m->data, count * 2, &cont->data[old_total * 2],
			count * 2, sizeof(double)) == NULL){
			return 0;
		}
	} else if(cont->data_imag != NULL && m->data_imag != NULL){
		if(um_dup_array(m->data, count, &cont->data[old_total],
			count, sizeof(double)) == NULL){
			return 0;
		}
		if(um_dup_array(m->data_imag, count, &cont->data_imag[old_total],
			count, sizeof(double)) == NULL){
			return 0;
		}
	} else if(m->data_imag == NULL){
		for(int64_t i = 0; i < count; ++i){
			cont->data[old_total + i] = m->data[2 * i];
			cont->data_imag[old_total + i] = m->data[2 * i + 1];
		}
	} else{
		for(int64_t i = 0; i < count; ++i){
			cont->data[old_total * 2 + i * 2] = m->data[i];
			cont->data[old_total * 2 + i * 2 + 1] = m->data_imag[i];
		}
	}
	
	cont->matrices[cont->matrix_num] = (U_Matrix_X_Cmpx){
		.rows = m->rows, .cols = m->cols,
		.data = &cont->data[old_total * soa],
		.data_imag = cont->data_imag == NULL
			? NULL : &cont->data_imag[old_total]
	};
	cont->matrix_num += 1;
	cont->total_data_num += count;
	return 1;
}

int uxc_remove_matrix(UX_Container *cont, U_Matrix_X *m);
int uxc_remove_matrix_cmpx(UX_Container_Cmpx *cont, U_Matrix_X_Cmpx *m);

int uxc_setCont_n_sameSize_matrix(
    UX_Container *cont, int32_t n, int32_t rows, int32_t cols
);
int uxc_setCont_n_sameSize_matrix_cmpx(
    UX_Container_Cmpx *cont, int32_t n, int32_t rows, int32_t cols
);

int uxc_add_n_sameSize_matrix(
    UX_Container *cont, int32_t n, int32_t rows, int32_t cols
);
int uxc_add_n_sameSize_matrix_cmpx(
    UX_Container_Cmpx *cont, int32_t n, int32_t rows, int32_t cols
);

int uxc_combine_containers(UX_Container *a, UX_Container *b,
    UX_Container *comb
);
int uxc_combine_containers_cmpx(UX_Container_Cmpx *a, UX_Container_Cmpx *b,
    UX_Container_Cmpx *comb
);

int uxc_convert_to_cmpx(UX_Container *a, UX_Container_Cmpx *b, int isSoA);
