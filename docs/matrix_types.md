# Matrix Types

This documentation exists for explaining behaviour of matrix variants.

## U_Matrix

### S_DENSE

Regular dense matrix. Not a good choice if matrix is too small.

- `variation` changes rarely because it is not an exact dynamic array.
- `sorted` is `1` always (signed). Reaching is O(1).
- `row_idx`, `row_ptr`, `col_idx` are `NULL` always.
- `nnz` is `-1` always.
- `capacity` is equal to `rows * cols` always.

### S_VECTOR

Almost exact same thing as S_DENSE. Most of the time they are considered
in same case with `S_DENSE`.

### S_SPARSE_COO

Stores triplets:  
A(i, j) = data  

|array | 0 | 1 | ... | nnz-1|
---|---|---|---|---
| `row_idx` | i_0 | i_1 | ... | i_(nnz-1) |
| `col_idx` | j_0 | j_1 | ... | j_(nnz-1) |
| `data`    | d_0 | d_1 | ... | d_(nnz-1) |
| `data_imag` | d_0 | d_1 | ... | d_(nnz-1) |

If data is complex and `elem` type is `ELE_CMPX`:
- `data_real[index] = data[2 * index]`
- `data_imag[index] = data[2 * index + 1]`

If data is complex and `elem` type is `ELE_CMPX_SoA` (structure of arrays):
- `data_real[index] = data[index]`
- `data_imag[index] = data_imag[index]`

General info:

- `variation` changes after every memory operation that can probably change
memory addresses
- `sorted` is `0` until it is signed. Can include more than one value for a
matrix index. Those values will be added while sorting. Every value addition
changes situation as not signed.
- `u_at` gives the first found value if a not signed matrix has more than one
value for same index.
- `row_ptr` is `NULL` always.
- `nnz` is `number of non-zeros`
- `capacity` is increasing x1.5 when it is full (nnz becomes equal to capacity
means matrix is full)

### S_VEC_SPARSE_COO

Almost exact same thing as S_SPARSE_COO, but for vectors. They are considered
in same case with `S_SPARSE_COO`.

### S_SPARSE_CSR

If CSR matrix is not signed, it is just the same as COO matrix except it uses
`row_ptr` instead of `row_idx`. row_ptr behaves exactly like row_idx until
matrix gets signed.

Signed CSR matrix is not changeable anymore. It is scalable with a value but
cannot change order of the values and indices. Also cannot add another value.
Signed CSR is almost a read only matrix.

`row_ptr` has two different meanings:

| | size | meaning |
---|---|---
| not signed | `capacity` | row index of every value, like COO |
| signed | `rows + 1` | start of every row, `row_ptr[rows] == nnz` |

## U_Matrix_X and U_Matrix_X_Cmpx

Small matrix types. They have only `rows`, `cols` and data pointers. There is no
`variation`, `sorted`, `storage` or `elem` info. They are always dense.

If matrix is complex (`U_Matrix_X_Cmpx`):
- `data_imag` is `NULL`: values are stored in `data` as re, im, re, im, ...
- `data_imag` is not `NULL`: matrix is SoA

`data` can be in heap (`ux_init`) or in an array of the user (`ux_wrap`). Check
[SMALL TYPES](/docs/STRUCTURE.md#small-types) for rules.

## UX_Container and UX_Container_Cmpx

-under construction-

Holds too many small matrices in one place. All values are in one `data` array
and `matrices` shows where every matrix is.

- If container is SoA (`data_imag` is not `NULL`), then all matrices are SoA.
- `uxc_at` and `uxc_at_cmpx` do not check anything, they are only for speed.
