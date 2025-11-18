#include "matrix.h"

/// @brief A function used to free a matrix. Does not set the passed pointer to
/// NULL.
/// @param mat The matrix which will be freed.
/// @return A NULL pointer if successful.
void *free_matrix(matrix_t *mat)
{
	if (!mat)
		return NULL;

	for (unsigned int i = 0; i < mat->height; i++)
		if (mat->matrix[i])
			free(mat->matrix[i]);

	if (mat->matrix)
		free(mat->matrix);

	free(mat);

	return NULL;
}

/// @brief A function used for allocating all the necessary memory for a matrix.
/// @param height The height of the matrix.
/// @param width The width of the matrix.
/// @return A pointer to the newly created matrix.
matrix_t *alloc_matrix(unsigned int height, unsigned int width)
{
	matrix_t *mat = malloc(sizeof(matrix_t));
	if (!mat)
		return free_matrix(mat);

	mat->height = height;
	mat->width = width;

	mat->matrix = malloc(height * sizeof(int *));
	if (!mat->matrix)
		return free_matrix(mat);

	for (unsigned int i = 0; i < height; i++) {
		mat->matrix[i] = calloc(width, sizeof(int));
		if (!mat->matrix[i])
			return free_matrix(mat);
	}
	return mat;
}
