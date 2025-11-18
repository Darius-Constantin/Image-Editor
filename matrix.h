#pragma once
#include "utils.h"

typedef struct matrix_t {
	int **matrix;
	unsigned int height, width;
} matrix_t;

void *free_matrix(matrix_t *mat);

matrix_t *alloc_matrix(unsigned int height, unsigned int width);
