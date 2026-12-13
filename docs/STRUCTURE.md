# Main Structure

- `U_`			Data Types
- `u_`			Function Names
- `um_`         Furnction Names For Small Types
- `..._cmpx`		Complex Value Specified

## Data Types

- `U_Matrix`            : Default Matrix Type
- `U_Vector`            : An alias to `U_Matrix`
- `U_Matrix_X`          : Small Matrix Type
- `U_Matrix_X_Cmpx`     : Small Complex Matrix Type
- `U_Vector_X`          : An alias to `U_Matrix_X`
- `U_Vector_X_Cmpx`     : An alias to `U_Matrix_X_Cmpx`

- `U_Matrix` (Has its own 3 storage type and 3 data element type)
- `U_Triplet` and `U_Triplet_Cmpx` Specified for triplet values (i, j, val) 
but instead use `STORE_SPARSE_COO` matrix.

## If matrix is `Sparse`
- `u..._init` : (must) init matrix (default 3x3)
- `u..._reserve`  : reserve if you know number of non-empty values, for sparse
