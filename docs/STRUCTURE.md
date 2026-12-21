# Main Structure

- `U_`			Data Types
- `u_`			Function Names
- `ux_`         Furnction Names For Small Types
- `..._cmpx`		Complex Value Specified

## Data Types

- `U_Matrix`            : Default Matrix Type
- `U_Vector`            : An alias to `U_Matrix`
- `U_Matrix_X`          : Small Matrix Type
- `U_Matrix_X_Cmpx`     : Small Complex Matrix Type
- `U_Vector_X`          : An alias to `U_Matrix_X`
- `U_Vector_X_Cmpx`     : An alias to `U_Matrix_X_Cmpx`

- `U_Matrix` (Has its own 5 storage type and 3 data element type)
- `U_Triplet` and `U_Triplet_Cmpx` Specified for triplet values (i, j, val) 
but instead use `S_SPARSE_COO` matrix.

## If matrix is `Sparse`
- `u..._init` : (must) init matrix (default capacity for sparse = 9)
- `u..._reserve`  : reserve if you know number of non-empty values, for sparse

CSR matrix is exactly like COO matrix until it is sorted: `m->sorted`

## Variation

- Sparse matrices have a variation info. That variation info increases after
every change that possible to change memory addresses of values in matrix
according to their matrix indexes (i, j).

-  `-2`:  init_failed || this matrix has a problem
-  `-1`:  freed (free_null used)
- 	`0`:  uninitalized
- `>=1`:  valid

- Every single memory change operation increases the variation eventhoug they
are in the same loop/function or even line.
- Library handles this implementation itself.

An example: User write a code that creates a sparse matrix and fills with some
values. Then picks a value with using `u_at` with using value's address in the
matrix (i, j). Then sends that sparse matrix another value however matrix's
capacity is full. Then umatrix library increases the variation number because 
data(which is a dynamic array) location in memry is changed. The address that
taken before is no longer available. User must check the variation value
of the taken address before(as `U_INDEX_ADDRESS` data type) using it again.

This implementation exist because considering the FEM and other sparse matrix
calculations, users mostly does not wants to look spesfically a value in an
index. If user wants this kind of unusual thing, we have to satisfy safety which
is costs almost nothing.

## `u_init`

- Defines a matrix in given pointer. Overrides if matris is already defined.
- There is a memory leak possibility if user sends an already defined matrix.
If this given matrix's data arrays (data, data_imag, row_idx, row_ptr, col_idx)
did dot freed, init overrides them and does not tries to free them.
Library does not prevents this circumstances because `init` logically must be
applied to a new thing.

## Error Handling

Check [ERROR HANDLING](/docs/error-handling.md) file to more detail.
- Shortly if a function operates successfully, returns 1; if not, returns 0.
- Only Um_Status is default 0 for no problem because it is an enum and first
value is UM_OK. Other error types gets another integer values.

## `u_at` and `u_at_dense`

They exist for reaching a spesific value. This should not used in core loops of
other funtion implementations for loops.

## `set_val` Does not exist for setting a bunch of values.

This implementation exist for only one or a few values. Use other methods to
set too many values in a matrix. Also assumes CSR matrix is not sorted and
breaks a sorted COO matrix.

# MEMORY

## Use `um_free` for UMATRIX arrays

For compatibility in windows. Use um_free for all arrays in this library.