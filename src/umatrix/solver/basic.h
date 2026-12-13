// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#ifndef BASIC_H_
#define BASIC_H_

#include "umatrix/matrix_types.h"

#include <complex.h>

// Gaussian elimination
double u_det(U_Matrix *a);
int u_inverse(U_Matrix *dst, U_Matrix *a);   // returns 0 if singular
int u_solve(U_Matrix *x, U_Matrix *a, U_Matrix *b); // solves a * x = b

#endif // BASIC_H_
