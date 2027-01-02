// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#define _POSIX_C_SOURCE 200112L

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "umatrix/error_handling/common.h"
#include "umatrix/um_memory.h"

void um_free(void *ptr){
#ifdef _WIN32
	_aligned_free(ptr);
#else
	free(ptr);
#endif
}

void *um_alloc_array(int64_t count, size_t elem_size){
	if(count < 0 || (uint64_t)count > SIZE_MAX / elem_size) return NULL;
	const size_t bytes = count == 0 ? 1 : (size_t)count * elem_size;
#ifdef _WIN32
	return _aligned_malloc(bytes, UM_ALIGN);
#else
	void *ptr = NULL;
	if(posix_memalign(&ptr, UM_ALIGN, bytes) != 0) return NULL;
	return ptr;
#endif
}

void *um_realloc_array(void *ptr, int64_t old_count, int64_t new_count,
	size_t elem_size
){
	if(old_count < 0) return NULL;
	void *dst = um_alloc_array(new_count, elem_size);
	if(dst == NULL) return NULL;
	const int64_t copy_count = old_count < new_count ? old_count : new_count;
	if(ptr != NULL && copy_count > 0){
		memcpy(dst, ptr, (size_t)copy_count * elem_size);
	}
	um_free(ptr);
	return dst;
}

TAGGED_RETURN_DUP_ARR um_dup_array(const void *src, int64_t alloc_count, void *aim,
	int64_t copy_count, size_t elem_size
){
	void *dst = NULL;
	if(aim == NULL){
		dst = um_alloc_array(alloc_count, elem_size);
	}
	else if((aim == NULL ? dst : aim) != NULL && copy_count > 0){
		memcpy((aim == NULL ? dst : aim), src, (size_t)copy_count * elem_size);
	}
	if(aim == NULL && dst == NULL){
		return (TAGGED_RETURN_DUP_ARR){
			.kind = RETURN_DUP_ARR_ERR,
			.values.err = 0
		};
	}
	if(aim != NULL){
		return (TAGGED_RETURN_DUP_ARR){
			.kind = RETURN_DUP_ARR_NULL,
			.values.arrptr = NULL
		};
	}
	return (TAGGED_RETURN_DUP_ARR){
		.kind = RETURN_DUP_ARR_PTR,
		.values.arrptr = dst
	};
}

int64_t um_grow_capacity(int64_t current, int64_t needed){
	if(current < 0){
		UM_ASSERT_MSG_LOGICAL(0, "current capacity cannot be negative");
		return -1;
	}
	if(needed <= current){
		UM_ASSERT_MSG_LOGICAL(0,
			"needed_cap(%" PRId64 ") <= current_cap(%" PRId64 ")",
			needed, current
		);
		return current;
	}
	int64_t capacity = current < 9 ? 9 : current;
	while(capacity < needed){
		int64_t half = capacity >> 1;
		if(capacity > INT64_MAX - half){
			return -1;
		}
		capacity += half;
	}
	return capacity;
}
