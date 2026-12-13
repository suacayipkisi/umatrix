// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#ifndef UM_COMMON_H
#define UM_COMMON_H

#include <stddef.h>

typedef enum Um_Status {
    UM_OK = 0,
    UM_ERR_NULL_PTR,
    UM_ERR_DIM_MISMATCH,
    UM_ERR_NOT_SQUARE,
    UM_ERR_OUT_OF_BOUNDS,
    UM_ERR_SINGULAR,
    UM_ERR_OOM,
    UM_ERR_MATH,
    UM_ERR_LOGICAL,
} Um_Status;

typedef void Um_Error_Handler(Um_Status status,
                              const char *category,
                              const char *func,
                              const char *file,
                              int line,
                              const char *msg);

/* return string name for a status code */
const char *um_strerror(Um_Status status);

/* Built-in error behaviors, selected with um_set_error_mode() */
typedef enum Um_Error_Mode {
    UM_ERROR_MODE_ABORT = 0,   /* print to stderr, then abort() (default) */
    UM_ERROR_MODE_LOG,         /* print to stderr, keep running */
    UM_ERROR_MODE_SILENT,      /* do nothing; query um_get_last_status() */
} Um_Error_Mode;

/* Select one of the built-in error behaviors */
void um_set_error_mode(Um_Error_Mode mode);

/* Install a custom error handler (NULL resets to UM_ERROR_MODE_ABORT) */
void um_set_error_handler(Um_Error_Handler *handler);
Um_Error_Handler *um_get_error_handler(void);

/* Thread-local last error state */
Um_Status um_get_last_status(void);
const char *um_get_last_error(void);
void um_clear_error(void);

/* Internal error reporter compiled into libumatrix.a */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 6, 7)))
#endif
void um_report_error(Um_Status status, const char *category, const char *func,
                     const char *file, int line, const char *fmt, ...);

/*
 * Always-active checks (work even when libumatrix.a is built in release mode).
 * Define UM_DISABLE_CHECKS at build time to strip them completely.
 */
#ifndef UM_DISABLE_CHECKS
    #define UM_CHECK(cond, status, category, fmt, ...)                         \
        do {                                                                   \
            if (!(cond)) {                                                     \
                um_report_error((status), (category),                          \
                                __func__, __FILE__, __LINE__,                  \
                                fmt __VA_OPT__(,) __VA_ARGS__);                \
            }                                                                  \
        } while (0)
#else
    #define UM_CHECK(cond, status, category, fmt, ...) ((void)0)
#endif

#define UM_ASSERT_MSG_LOGICAL(cond, fmt, ...) \
    UM_CHECK((cond), UM_ERR_LOGICAL, "LOGICAL",         \
        fmt __VA_OPT__(,) __VA_ARGS__)

#define UM_ASSERT_MSG_MEMORY(cond, fmt, ...) \
    UM_CHECK((cond), UM_ERR_OOM, "MEMORY",              \
        fmt __VA_OPT__(,) __VA_ARGS__)

#define UM_ASSERT_DIM(cond, fmt, ...) \
    UM_CHECK((cond), UM_ERR_DIM_MISMATCH, "DIM",        \
        fmt __VA_OPT__(,) __VA_ARGS__)

#define UM_ASSERT_MATH(cond, fmt, ...) \
    UM_CHECK((cond), UM_ERR_MATH, "MATH",               \
        fmt __VA_OPT__(,) __VA_ARGS__)

#define UM_ASSERT_NOT_NULL(ptr) \
    UM_CHECK((ptr) != NULL, UM_ERR_NULL_PTR, "NULL",    \
        "unexpected NULL pointer: %s", #ptr)

/*
 * Hot-path bounds checks (used in inline element accessors like um_at).
 * Disabled under NDEBUG unless UM_ENABLE_BOUNDS_CHECK is defined.
 */
#if !defined(NDEBUG) || defined(UM_ENABLE_BOUNDS_CHECK)
    #define UM_ASSERT_BOUNDS(cond, fmt, ...) \
        UM_CHECK((cond), UM_ERR_OUT_OF_BOUNDS, "BOUNDS",    \
            fmt __VA_OPT__(,) __VA_ARGS__)
#else
    #define UM_ASSERT_BOUNDS(cond, fmt, ...) ((void)0)
#endif

/* Generic assert hook
 * (can be overridden by defining UM_ASSERT before including)
 */
#ifndef UM_ASSERT
    #define UM_ASSERT(cond) \
        UM_CHECK((cond), UM_ERR_LOGICAL, "ASSERT",          \
            "assertion failed: %s", #cond)
#endif

#endif // UM_COMMON_H
