# Matrix Types

this documentation exist for explaining behaviour of matrix variants.

## U_Matrix

### S_DENSE

Regular dense matrix. Not a good choice if matrix is too small;

- `variation` changes rarely because all its not an exact dynamic array.
- `sorted` is `1` always. reaching is O(1).
- `row_idx`, `row_ptr`, `col_idx` is `NULL` always.
- `nnz` is `-1` always.
- `capacity` is equal to `rows * cols` alwys.

### S_VECTOR

Almost exact same thing with S_DENSE. Most of the time they are considered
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

IF data is complex and `elem` type is `ELE_CMPX_SoA` (structure of arrays):
- `data_real[index] = data[index]`
- `data_imag[index] = data_imag[index]`

General info:

- `variation` changes after every memory operation that probable to change
memory addresses
- `sorted` is `0` until it is sorted. can include more than one value for a
matrix index. Those values will be added while sorting. Every value addition
changes situation as non-sorted.
- `row_ptr`, is `NULL` always.
- `nnz` is `number of non-zeros`
- `capacity` is increasing x1.5 when it is full (nnz becomes equal to capacity
means matrix is full)

### S_SPARSE_CSR

If CSR matrix is not sortes, it is just same with COO matrix except uses
`row_ptr` instead of `row_idx`. row_ptr behaves exactly like row_idx until
matrix is getting sorted.

Sorted CSR matrix cannot changeable anymore. Can scaleable with a value but
cannot change order of the values and indices. Also cannot add another value.
Signed(sorted) CSR is almost a read only matrix.

