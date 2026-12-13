# Error Handling

All error reporting in umatrix goes through `src/umatrix/common.h`
(implementation in `src/umatrix/common.c`). This document describes the
status codes, the error modes, the check macros and the build flags that
control them.

## Overview

When a check fails, the following happens:

1. A check macro (`UM_ASSERT_*`, `UM_CHECK`) evaluates its condition.
2. If the condition is false, `um_report_error()` is called with a status
   code, a category string and a printf-style message.
3. The formatted message and the status are stored in **thread-local**
   "last error" storage.
4. The active error handler is called. By default it prints to `stderr`
   and calls `abort()`.

```
[UMATRIX][<category>] <func> (<file>:<line>) [<um_strerror(status)>]: <message>
```

Example:

```
[UMATRIX][DIM] um_add (elemental.c:42) [dimension mismatch]: a is 2x3, b is 3x2
```

## Status codes (`Um_Status`)

| Code                   | `um_strerror()` text     | Meaning / when it is used                                                    | Raised by                      |
|------------------------|--------------------------|------------------------------------------------------------------------------|--------------------------------|
| `UM_OK` (0)            | `"OK"`                   | No error. Value of the last status after `um_clear_error()`.                 | -                              |
| `UM_ERR_NULL_PTR`      | `"NULL pointer"`         | A required pointer argument (matrix, data buffer, output) is `NULL`.         | `UM_ASSERT_NOT_NULL`           |
| `UM_ERR_DIM_MISMATCH`  | `"dimension mismatch"`   | Operand shapes are incompatible (e.g. `A + B` with different sizes, `A * B` with `A.cols != B.rows`). | `UM_ASSERT_DIM`                |
| `UM_ERR_NOT_SQUARE`    | `"matrix is not square"` | The operation needs `rows == cols` (determinant, inverse, solver, ...).     | `UM_CHECK` directly (no dedicated macro yet) |
| `UM_ERR_OUT_OF_BOUNDS` | `"index out of bounds"`  | An element index `(i, j)` is outside the matrix.                             | `UM_ASSERT_BOUNDS`             |
| `UM_ERR_SINGULAR`      | `"singular matrix"`      | The matrix is singular (zero determinant / zero pivot), so it cannot be inverted or solved. | Reserved, not raised yet       |
| `UM_ERR_OOM`           | `"out of memory"`        | A memory allocation (`malloc`, `calloc`, `realloc`) failed.                  | `UM_ASSERT_MSG_MEMORY`         |
| `UM_ERR_MATH`          | `"math error"`           | Numerical problem: division by zero, NaN/Inf result, invalid domain.         | `UM_ASSERT_MATH`               |
| `UM_ERR_LOGICAL`       | `"logical error"`        | Wrong API usage or a broken internal invariant (e.g. unsupported matrix type). | `UM_ASSERT_MSG_LOGICAL`, `UM_ASSERT` |

Any value outside the enum makes `um_strerror()` return `"unknown error"`.

## Check macros

| Macro                                   | Status                 | Category    | Active when                                   |
|-----------------------------------------|------------------------|-------------|-----------------------------------------------|
| `UM_CHECK(cond, status, category, fmt, ...)` | any                    | any         | always, unless `UM_DISABLE_CHECKS`            |
| `UM_ASSERT_NOT_NULL(ptr)`               | `UM_ERR_NULL_PTR`      | `"NULL"`    | always, unless `UM_DISABLE_CHECKS`            |
| `UM_ASSERT_DIM(cond, fmt, ...)`         | `UM_ERR_DIM_MISMATCH`  | `"DIM"`     | always, unless `UM_DISABLE_CHECKS`            |
| `UM_ASSERT_MATH(cond, fmt, ...)`        | `UM_ERR_MATH`          | `"MATH"`    | always, unless `UM_DISABLE_CHECKS`            |
| `UM_ASSERT_MSG_MEMORY(cond, fmt, ...)`  | `UM_ERR_OOM`           | `"MEMORY"`  | always, unless `UM_DISABLE_CHECKS`            |
| `UM_ASSERT_MSG_LOGICAL(cond, fmt, ...)` | `UM_ERR_LOGICAL`       | `"LOGICAL"` | always, unless `UM_DISABLE_CHECKS`            |
| `UM_ASSERT(cond)`                       | `UM_ERR_LOGICAL`       | `"ASSERT"`  | always, unless `UM_DISABLE_CHECKS`; can be overridden |
| `UM_ASSERT_BOUNDS(cond, fmt, ...)`      | `UM_ERR_OUT_OF_BOUNDS` | `"BOUNDS"`  | debug builds, or with `UM_ENABLE_BOUNDS_CHECK` |

`UM_ASSERT_NOT_NULL` and `UM_ASSERT` build their message from the
stringified expression (`#ptr`, `#cond`), so they take no format string.

Usage inside the library:

```c
UM_ASSERT_NOT_NULL(a);
UM_ASSERT_DIM(a->rows == b->rows && a->cols == b->cols,
              "a is %zux%zu, b is %zux%zu", a->rows, a->cols, b->rows, b->cols);
UM_CHECK(a->rows == a->cols, UM_ERR_NOT_SQUARE, "DIM",
         "matrix must be square, got %zux%zu", a->rows, a->cols);
```

## Error modes (`Um_Error_Mode`)

Select one with `um_set_error_mode()`.

| Mode                           | Prints to `stderr` | Stops the program | Notes                                   |
|--------------------------------|:------------------:|:-----------------:|-----------------------------------------|
| `UM_ERROR_MODE_ABORT` (default) | yes                | yes, `abort()`    | Recommended for development.            |
| `UM_ERROR_MODE_LOG`             | yes                | no                | Execution continues after the check.    |
| `UM_ERROR_MODE_SILENT`          | no                 | no                | Inspect `um_get_last_status()` yourself. |

Passing a value outside the enum falls back to `UM_ERROR_MODE_ABORT`.

> **Warning:** the check macros do not `return`. In `LOG` and `SILENT` mode
> the function that failed a check keeps running with the invalid input
> (for example a `NULL` pointer or mismatched sizes). That can cause a crash
> or garbage results right after the error is reported. Use these modes only
> if the called function also guards against the failure, or for
> diagnostics.

## Custom error handler

```c
typedef void Um_Error_Handler(Um_Status status, const char *category,
                              const char *func, const char *file,
                              int line, const char *msg);

void um_set_error_handler(Um_Error_Handler *handler);  /* NULL -> default abort handler */
Um_Error_Handler *um_get_error_handler(void);
```

- The handler is called after the last error state has already been updated,
  so `um_get_last_status()` / `um_get_last_error()` are valid inside it.
- `msg` points to the thread-local error buffer. It stays valid only until
  the next error in the same thread, so copy it if you need to keep it.
- If the handler returns, execution continues the same way as in `LOG` mode.
  To stop, call `abort()`, `exit()` or `longjmp()` from the handler.
- `um_set_error_mode()` and `um_set_error_handler()` change the same global
  handler, so whichever is called last wins.

Example:

```c
static void my_handler(Um_Status status, const char *category, const char *func,
                       const char *file, int line, const char *msg)
{
    fprintf(stderr, "umatrix error %d (%s) in %s: %s\n",
            (int)status, category, func, msg);
    (void)file;
    (void)line;
}

um_set_error_handler(my_handler);
```

## Last error state

```c
Um_Status   um_get_last_status(void);  /* status of the last reported error  */
const char *um_get_last_error(void);   /* formatted message, "" if none      */
void        um_clear_error(void);      /* reset to UM_OK and ""              */
```

- The state is **thread-local**: each thread sees only its own errors.
- The state is **sticky**: successful calls do not reset it. Call
  `um_clear_error()` before the operation you want to check.
- Messages longer than `UM_ERROR_BUF_SIZE - 1` characters are truncated.

Typical pattern in `SILENT` mode:

```c
um_set_error_mode(UM_ERROR_MODE_SILENT);

um_clear_error();
double det = um_det(a);
if (um_get_last_status() != UM_OK) {
    fprintf(stderr, "det failed: %s (%s)\n",
            um_strerror(um_get_last_status()), um_get_last_error());
}
```

## Build-time flags

| Flag                      | Effect                                                                                     |
|---------------------------|--------------------------------------------------------------------------------------------|
| `UM_DISABLE_CHECKS`       | Removes every check macro (`UM_CHECK` and everything built on it, bounds checks included). |
| `NDEBUG`                  | Disables `UM_ASSERT_BOUNDS` only. All other checks stay active.                            |
| `UM_ENABLE_BOUNDS_CHECK`  | Keeps `UM_ASSERT_BOUNDS` active even with `NDEBUG`.                                         |
| `UM_ASSERT`               | Define it before including `common.h` to replace the generic assert.                       |
| `UM_ERROR_BUF_SIZE`       | Size of the error message buffer (default 512). Only has effect when building `common.c`.  |

## Thread safety

- The last error state (status and message) is per thread.
- The active handler is a single global pointer. Set the error mode or
  handler once at startup, before other threads start using the library;
  changing it while other threads are running is not synchronized.
