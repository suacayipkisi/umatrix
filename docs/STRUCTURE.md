# Main Structure

- `U_`			Data Types
- `u_`			Function Names
- `ux_`         Function Names For Small Types
- `uxc_`        Function Names For Container Of Small Types
- `..._cmpx`		Complex Value Specified

## Data Types

- `U_Matrix`            : Default Matrix Type
- `U_Vector`            : An alias to `U_Matrix`
- `U_Matrix_X`          : Small Matrix Type
- `U_Matrix_X_Cmpx`     : Small Complex Matrix Type
- `U_Vector_X`          : An alias to `U_Matrix_X`
- `U_Vector_X_Cmpx`     : An alias to `U_Matrix_X_Cmpx`
- `UX_Container`        : Container Of Small Matrices
- `UX_Container_Cmpx`   : Container Of Small Complex Matrices

- `U_Matrix` (Has its own 5 storage types and 3 data element types)
- `U_Triplet` and `U_Triplet_Cmpx` Specified for triplet values (i, j, val) 
but instead use `S_SPARSE_COO` matrix.

## If matrix is `Sparse`
- `u..._init` : (must) init matrix (default capacity for sparse = 9)
- `u..._reserve`  : reserve if you know number of non-empty values, for sparse

CSR matrix is exactly like COO matrix until it is signed: `m->sorted`

In this library `signed` means matrix is sorted (`m->sorted == 1`).

## Variation

- Sparse matrices have a variation info. That variation info increases after
every change that can possibly change memory addresses of values in matrix
according to their matrix indexes (i, j).

-  `-2`:  init_failed || this matrix has a problem
-  `-1`:  freed (free_null used)
- 	`0`:  uninitialized
- `>=1`:  valid

- Every single memory change operation increases the variation even though they
are in the same loop/function or even line.
- Library handles this implementation itself.

An example: User writes a code that creates a sparse matrix and fills with some
values. Then picks a value with using `u_at` with using value's address in the
matrix (i, j). Then sends that sparse matrix another value however matrix's
capacity is full. Then umatrix library increases the variation number because 
data (which is a dynamic array) location in memory is changed. The address that
was taken before is no longer available. User must check the variation value
of the taken address before (as `U_INDEX_ADDRESS` data type) using it again.

This implementation exists because considering the FEM and other sparse matrix
calculations, users mostly do not want to look specifically at a value in an
index. If user wants this kind of unusual thing, we have to satisfy safety which
costs almost nothing.

## `u_init`

- Defines a matrix in given pointer. Overrides if matrix is already defined.
- There is a memory leak possibility if user sends an already defined matrix.
If this given matrix's data arrays (data, data_imag, row_idx, row_ptr, col_idx)
are not freed, init overrides them and does not try to free them.
Library does not prevent these circumstances because `init` logically must be
applied to a new thing.

## Error Handling

Check [ERROR HANDLING](/docs/error-handling.md) file for more detail.
- Shortly if a function operates successfully, returns 1; if not, returns 0.
- Only Um_Status is default 0 for no problem because it is an enum and first
value is UM_OK. Other error types get other integer values.

## `u_at` and `u_at_dense`

They exist for reaching a specific value. This should not be used in core loops
of other function implementations for loops.

## `set_val` Does not exist for setting a bunch of values.

This implementation exists for only one or a few values. Use other methods to
set too many values in a matrix. Also assumes CSR matrix is not signed and
breaks a signed COO matrix.

- Dense: overrides the old value.
- Sparse: adds a new value to the end, does not look for the old one.
- Signed CSR: returns 0, cannot add a value.
- Real `set_val` in a complex matrix sets imag value as 0.0.
- `u_set_val_cmpx` in a real matrix returns 0.
- Every successful `set_val` increases variation, for dense too.

If sparse matrix is full, capacity grows x1.5 (`u_grow`). If you know how many
values you will add, use `u_reserve` first. Then matrix does not grow again and
again.

## `u_fill`, `u_zeros` and `u_identity`

- `u_fill`: only for dense and vector. Sparse returns 0.
- `u_zeros`: writes zero in dense. In sparse, removes all values and capacity
becomes 9 again, so reserved memory is lost.
- `u_identity`: matrix must be square. Vectors return 0. Sparse matrix becomes
signed.

## `u_copy` and `u_set_reusable`

- `u_copy`: does not free old arrays of `out`, like `u_init`. Free it before if
it is already defined.
- `u_set_reusable`: frees the old matrix, then applies `u_init`.

# SMALL TYPES

`U_Matrix` is for huge matrices. Small types are for small but too many
matrices, like element matrices in FEM.

## `ux_init`

- Takes memory from heap. Must be released with `ux_free_null`.
- Values are not zero after `ux_init`, there are garbage values in it. `u_init`
is same. Set values before reading or adding on them.

## `ux_wrap` and `ux_wrap_cmpx`

Makes a small matrix from an array of the user. Does not allocate memory and
does not copy anything.

```c
double buf[9] = {0};
U_Matrix_X m = ux_wrap(buf, 3, 3);
ux_set_val(&m, 0, 0, 5.0);
```

Array can be in stack or heap. Library does not know which one it is and does
not check it. These rules are up to the user:

- Never send a wrapped stack array to `ux_free_null`. It always tries to free
`data`, this is undefined behaviour for stack.
- Who takes the memory, releases it. If array comes from `malloc` use `free`, if
it comes from `um_alloc_array` use `um_free`.
- Do not return a wrapped stack array from a function. Array dies when function
ends and `data` shows a dead place. Sending it into another function is safe.
- If you `realloc` the array, wrap it again. Address can change.
- Array must have `rows * cols` doubles. For `ux_wrap_cmpx`, if `imag_buf` is
`NULL` then `real_buf` must have `2 * rows * cols` doubles.
- Do not use too big arrays in stack. Stack is generally 8 MB in linux and 1 MB
in windows.

## Which one should I use?

- A temporary small matrix in a loop: stack array and `ux_wrap`.
- A small matrix that must live after function ends: `ux_init`.
- A huge matrix: `U_Matrix`.

Do not use `ux_init` and `ux_free_null` in every step of a loop. Taking memory
can cost as much as the calculation for a 3x3 matrix. Take it once and use it
again.

## `ux_at` and `ux_at_cmpx`

They do not check `NULL` or bounds, because they are for speed. Sending correct
indices is up to the user. `ux_set_val` checks them.

# MEMORY

## Use `um_free` for UMATRIX arrays

For compatibility in windows. Use um_free for all arrays in this library.

- An array from `um_alloc_array` must be released with `um_free`, not `free`.
- An array from `malloc` must be released with `free`, not `um_free`.

In linux both are same, but in windows mixing them breaks the program.
