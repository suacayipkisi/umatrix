# Umatrix design notes

Short notes on the architectural decisions behind umatrix and the reasoning
behind them.

---

## 1. Project layout and build model

- **`.h` + `.c`, not header-only.** Headers hold types, declarations and
  `static inline` helpers; `.c` files hold function bodies. The library is built
  into `libumatrix.a` and users link against it (`-lumatrix -lm`).
  - Declarations may repeat; a function definition must exist exactly once in
    the whole program, otherwise the linker reports `multiple definition`.
  - An include guard (`#ifndef X_H_`) only protects a single translation unit.
    Every `.c` file is compiled from scratch, so guards do nothing across
    files.
  - `static inline` functions may live in headers: each translation unit gets
    its own private copy, so they never collide at link time.
- **CMakeLists.txt** finds every `.c` under `src/` and `examples/` recursively
  and builds `Debug` (`-O0 -g3`, ASan + UBSan) or `Release` (`-O2 -DNDEBUG`)
  via `CMAKE_BUILD_TYPE`. Added or removed `.c` files are noticed on the next
  build (`CONFIGURE_DEPENDS`). Use one build directory per configuration.
- **clangd does not read CMakeLists.txt.** Its flags come from
  `compile_flags.txt`, which must be kept in sync by hand.
- **Include paths:** always `#include "umatrix/..."`. A quoted include looks
  next to the including file first, then in `-I` paths, then in system paths.
  A generic name like `"memory.h"` would also clash with glibc's
  `/usr/include/memory.h`, hence the `um_` prefix on `um_memory.h`.
- **Module split:** `error_handling/common` (errors), `matrix_types` (types,
  init/free/at), `um_memory` (allocation helpers `um_*`, internal),
  `regular_operations` (fill, zeros, identity, ...), `solver/`.

## 2. Toolchain and C standard

- Built and tested: Linux GCC and Clang. Windows: MinGW-w64 GCC cross build,
  run under Wine. MSVC: not built yet.
- The code is written to compile with GCC, Clang and MSVC:
  - Complex values are plain `double` arrays (interleaved or SoA), not C99
    `_Complex`, which MSVC's C compiler does not support.
  - Thread-local storage has an `_MSC_VER` branch (`__declspec(thread)`).
  - Aligned allocation uses `_aligned_malloc` / `_aligned_free` on `_WIN32`.
  - `__attribute__` is guarded by `__GNUC__` / `__clang__`.
- CMake generates the build files on every platform (Makefiles, Ninja, Visual
  Studio).
- Standard: `-std=c17`. Warnings: `-Wall -Wextra -Wpedantic -Wshadow
  -Wconversion -Wstrict-prototypes`.

## 3. Macros

- Use a macro only for what a function cannot do: `__FILE__` / `__LINE__` /
  `__func__` capture, stringification (`#x`), compile-time configuration,
  include guards. Anything that computes a value is a `static inline` function.
- Multi-statement macros are wrapped in `do { ... } while (0)` so they behave
  as one statement inside `if/else`.
- **No early-return macro** (`UM_CHECK_RET` / `UM_RET_IF`). Hidden `return`s
  make control flow invisible; error checks stay as explicit blocks:
  ```c
  if(m == NULL){
      UM_ASSERT_NOT_NULL(m);
      return 0;
  }
  ```

## 4. Error handling

Details in `docs/error-handling.md`.

- Functions return `1` on success and `0` on failure.
- `Um_Status` enum + `um_strerror()` (named after C's `strerror`).
- Behavior chosen with an enum, not by knowing handler names:
  `um_set_error_mode(UM_ERROR_MODE_ABORT | LOG | SILENT)`. Custom behavior via
  `um_set_error_handler()`.
- `Um_Error_Handler` is a **function type**, not a pointer typedef, so the `*`
  stays visible at every use: `Um_Error_Handler *h`.
- `UM_CHECK` reports and **never returns**. In LOG/SILENT mode execution
  continues, which is why every check is followed by an explicit `return`.
- File/line in messages point to where the check sits inside the library, not
  to the user's call site (use a debugger backtrace for that).
- The handler is one global pointer; the last-error state is `thread_local`.
- The message buffer is a fixed-size `thread_local` array: no `malloc` on the
  error path (it may be reporting an out-of-memory error).
- `UM_ASSERT_BOUNDS` is compiled out under `NDEBUG` (hot path) unless
  `UM_ENABLE_BOUNDS_CHECK` is defined; all other checks stay on unless
  `UM_DISABLE_CHECKS`.

## 5. Data model

- **Two independent axes instead of a combined enum:** `U_Storage` (dense,
  COO, CSR, vector, sparse vector) × `U_Elem` (real, interleaved complex, SoA
  complex). Functions dispatch with a `switch` instead of one function per
  combination.
- **Sparse indices live in separate arrays** (`row_idx`/`row_ptr`, `col_idx`),
  not inside a per-value struct. Dense matrices pay zero per-element overhead;
  their index pointers are `NULL`. A compile-time `#ifdef` to add/remove fields
  would break the ABI and forbid mixing dense and sparse in one program.
- **COO vs CSR:** COO stores `(row, col, value)` per entry, cheap to append.
  CSR stores one `row_ptr` per row (`rows + 1` entries, `row_ptr[rows] == nnz`),
  O(1) row access, cache friendly, the standard for SpMV and solvers. Build in
  COO, convert to CSR before computing.
- **A vector is a matrix** with one row or one column; `U_Vector` is only an
  alias. Element `k` is `data[k]` in both orientations.
- **Complex layout:** interleaved (`re, im, re, im`) or SoA (`data` = re,
  `data_imag` = im). SoA vectorizes better for heavy kernels. Native
  `double complex` and a hand-written struct generate the same code at `-O2`;
  layout matters far more than the type.
- **Small matrices** (`U_Matrix_X`, `ux_*`) are a separate, lighter type with
  no storage/elem/variation fields.
- **`ux_wrap` instead of a separate stack type.** `U_Matrix_X` only holds a
  pointer, so the same type and functions work for stack and heap.
- **No `owns_data` field.** The library does not track who owns `data`. Not
  freeing a wrapped stack array is the job of the user. Rules are in
  `docs/STRUCTURE.md`.

## 6. Index types

| quantity | type | why |
|---|---|---|
| row / column index | `int32_t` | hot loops and memory bandwidth; signed for interop (MKL, METIS, cuSPARSE) |
| nnz, capacity, CSR `row_ptr`, dense offset `i*cols+j` | `int64_t` | `rows*cols` overflows `int32_t` at 46341² |
| byte counts for allocation | `size_t` with overflow check | only at the allocation boundary |

Never use `long` for sizes: it is 32-bit on Windows.

## 7. `variation` and stable addresses

- Every operation that may move a matrix's buffers increments `variation`.
- `u_at` returns `U_INDEX_ADDRESS { variation_num, address }`; before reusing
  an address, `u_addr_is_valid` compares it against the matrix's current
  `variation`.
- Values: `0` uninitialized, `-1` freed, `-2` init failure, `>= 1` valid.

## 8. Performance fundamentals

- **Kernels don't use accessors.** `u_at` / `u_at_dense` are for occasional
  single-element access. A kernel validates once at entry, then loops over the
  raw `data` pointer: no per-element branches or calls, so the compiler can
  vectorize.
- **`memset` for zeroing doubles** is valid because in IEEE 754 all-zero bits
  are `+0.0`. `memset` writes bytes, so it cannot write `1.0` or any value
  whose 8 bytes differ. Dense `u_identity` = `memset` + write the `rows`
  diagonal entries at offset `i * (cols + 1)`.
- **Alignment:** the CPU moves memory in 64-byte cache lines; AVX-512 loads
  are 64 bytes. `malloc` only guarantees 16-byte alignment, so wide loads
  straddle two lines (split loads). All arrays come from `um_alloc_array`,
  which returns 64-byte-aligned memory:
  - POSIX: `posix_memalign(&p, 64, size)` with the exact size, freed with
    `free`. `aligned_alloc` is avoided: it requires the size to be a multiple
    of the alignment, and rounding up hides small overflows from ASan (writes
    into the padding are legal memory). With exact sizes, ASan reports an
    off-by-one write. Under `-std=c17`, `posix_memalign` needs
    `#define _POSIX_C_SOURCE 200112L` before any include in that file.
  - Windows: `_aligned_malloc` / `_aligned_free`. Calling plain `free` on it
    crashes, so **every library buffer is released with `um_free`**.
  - There is no aligned `realloc`; `um_realloc_array(ptr, old, new, size)`
    allocates, copies and frees.
  - `ux_wrap` arrays come from the user and may not be 64-byte aligned, so
    `ux_*` functions must not assume it.
- **Taking memory costs time.** For a 3x3 multiplication (`-O2`, one thread):
  stack about 7 ns, `ux_init` + `ux_free_null` every time about 15 ns, one heap
  array used again about 7 ns. Heap is not slow, taking memory every time is.
- **Sparse arrays grow x1.5**, so adding a value is O(1) on average.
- **CPU flags:** without `-march`, GCC uses only SSE2 on x86-64 (2 doubles in
  one instruction). AVX2 has 4, AVX-512 has 8. `UM_NATIVE` and `UM_MARCH` open
  them. They are off by default, because the program can crash on a CPU that
  does not have them.
- **Rounding up** to a multiple (general technique, no longer used by the
  allocator): `((n + a - 1) / a) * a`. The bit trick `(n + a - 1) & ~(a - 1)`
  gives the same result only when `a` is a power of two; the compiler emits
  the same code for a constant power of two anyway.
- **Overflow guards mirror the operation:** adding `a - 1` requires
  `n <= SIZE_MAX - (a - 1)`.
- **`_Static_assert`** checks compile-time constants (`sizeof`, macros) at zero
  runtime cost, e.g. that `UM_ALIGN` is a power of two.

## 9. Memory placement on servers (NUMA, first touch)

- **Pages are assigned lazily.** `malloc` / `posix_memalign` reserve address
  space only. Physical RAM is attached in 4 KB pages on the first write (a
  page fault: the kernel finds a page, zeroes it, maps it). The first write to
  fresh memory is therefore slower than later ones.
- **NUMA:** on multi-socket servers (and some single-socket server chips, e.g.
  AMD EPYC with NPS > 1 or Intel Xeon with Sub-NUMA Clustering) each socket has
  its own RAM. Local access is fast; remote access goes over the socket link
  and is roughly 1.5-2x slower. Desktop and laptop CPUs are a single node
  (`lscpu`: "NUMA node(s): 1"), so none of this shows there.
- **First touch policy:** Linux places a page on the node of the thread that
  first writes it. If one thread initializes a matrix, every page lands on one
  node; in a later parallel kernel, threads on the other socket read remote
  memory and one memory controller carries the whole load.
- **Rules in umatrix:**
  - `u_init` never touches the buffers it allocates.
  - Dense init/fill runs in parallel with the same `schedule(static)`
    partitioning as the compute kernels, so each thread first touches the
    slice it will later work on.
  - Partitioning is consistent: every kernel that fills or reads a matrix
    gives the same row ranges to the same threads.
  - Sparse (CSR) assembly and COO -> CSR conversion are done in parallel row
    blocks, balanced by nnz, each block built by the thread that processes it
    in SpMV. The stiffness matrix is read on every solver iteration, so a
    serial build costs bandwidth on every iteration.
  - `calloc` is not an option: there is no aligned `calloc`.
- **Running on a server:**
  - Pin threads, otherwise first-touch locality is lost when threads migrate:
    `OMP_PROC_BIND=close OMP_PLACES=cores`.
  - `numactl --hardware` shows the topology; `numactl --interleave=all`
    spreads memory across nodes for data that only one thread can fill.
- **Clusters:** threads cannot reach another machine's memory. FEM codes scale
  across machines with MPI and domain decomposition (one rank per NUMA node or
  per core, as in PETSc and Trilinos). umatrix stays the fast local library
  inside each rank, so it must stay thread-safe and avoid global state;
  communication belongs to the FEM layer.
