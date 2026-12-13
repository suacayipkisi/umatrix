# Main Structure

- `U_`			Data Types
- `u_`			Function Names
- `..._cmpx`		Complex Value Specified

## First define a matrix according to its type
types: 
- `U_Matrix` (Has its own 3 storage type and 3 data element type)
- `U_Triplet` and `U_Triplet_Cmpx` Specified for triplet values (i, j, val) but instead use `STORE_SPARSE_COO` matrix.


## If matrix is `Sparse`
- `um_...init_...` : (must) init matrix (default 3x3)
- `um_...reserve`  : if you know number of non-empty values, reserve

