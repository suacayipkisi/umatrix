// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#ifndef UM_MEMORY_H_
#define UM_MEMORY_H_

#include <stddef.h>
#include <stdint.h>
#ifdef _WIN32
#include <malloc.h>
#endif

#ifndef UM_ALIGN
#define UM_ALIGN 64
#endif

_Static_assert((UM_ALIGN & (UM_ALIGN - 1)) == 0,
    "UM_ALIGN must be a power of two");
_Static_assert(UM_ALIGN >= sizeof(void *),
    "UM_ALIGN must be at least pointer size");

void um_free(void *ptr);

void *um_alloc_array(int64_t count, size_t elem_size);

void *um_realloc_array(void *ptr, int64_t old_count, int64_t new_count,
	size_t elem_size
);

/* - send aim if copy destination array is already exist and have enough
 * space to apply copy operation.
 * - send aim as NULL if there is no array defined yet (like first definition)
 * - returns destination pointer (aim or newly allocated), NULL on error
 */
void *um_dup_array(const void *src, int64_t alloc_count,
    void *aim, int64_t copy_count, size_t elem_size
);

int64_t um_grow_capacity(int64_t cur, int64_t needed);

#endif // UM_MEMORY_H_
