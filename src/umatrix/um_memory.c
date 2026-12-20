// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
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
	size_t bytes = count == 0 ? 1 : (size_t)count * elem_size;
	if(bytes > SIZE_MAX - (UM_ALIGN - 1)) return NULL;
	bytes = ((bytes + UM_ALIGN - 1) / UM_ALIGN) * UM_ALIGN;
#ifdef _WIN32
	return _aligned_malloc(bytes, UM_ALIGN);
#else
	return aligned_alloc(UM_ALIGN, bytes);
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

void *um_dup_array(const void *src, int64_t alloc_count,
	int64_t copy_count, size_t elem_size
){
	void *dst = um_alloc_array(alloc_count, elem_size);
	if(dst != NULL && copy_count > 0){
		memcpy(dst, src, (size_t)copy_count * elem_size);
	}
	return dst;
}
