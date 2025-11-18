#include "image.h"

/// @brief A function used to free a given image. Does not set the passed
/// pointer to NULL.
/// @param image A pointer to the image which will be freed.
/// @return A NULL pointer if successful.
void *free_image(image_t *image)
{
	if (!image)
		return NULL;

	for (u8 c = 0; c < image->number_of_channels; c++)
		if (image->channels[c])
			free_matrix(image->channels[c]);

	if (image->channels)
		free(image->channels);

	free(image);

	return NULL;
}

/// @brief A function used for allocating all the necessary memory for an image.
/// @param number_of_channels The number of channels (RGB) the image will store.
/// @param height The height of the image.
/// @param width The width of the image.
/// @param type The format of the image (TWO_TONE, GRAYSCALE, COLORED).
/// @return A pointer to the newly created image.
image_t *alloc_image(unsigned short int number_of_channels,
					 u32 height, u32 width,
					 enum image_format type)
{
	image_t *image = malloc(sizeof(image_t));
	if (!image)
		return free_image(image);

	image->max_value = 0;
	image->number_of_channels = number_of_channels;
	image->height = height;
	image->width = width;
	image_select_area(image, 0, 0, height, width, FALSE);
	image->type = type;

	image->channels = malloc(number_of_channels * sizeof(matrix_t *));
	if (!image->channels)
		return free_image(image);

	for (int i = 0; i < number_of_channels; i++) {
		image->channels[i] = alloc_matrix(height, width);
		if (!image->channels[i])
			return free_image(image);
	}

	return image;
}

/// @brief A function used to read the values of pixels from a binary netpbm
/// file. The supplied file will always be reopened in binary reading. Reading
/// happens as such: the function will attempt to read a new value for as long
/// as possible. If reading is successful, the value will be stored in the
/// image, after which another number_of_channels - 1 values must be read. If
/// this cannot be done, the function will return, meaning the given file was
/// corrupted (the number of values was not a multiple of the number of
/// channels).
/// @param file The file which will be reopened in binary reading.
/// @param image The image where the read values will be stored.
void read_binary(FILE *file, image_t *image)
{
	u8 buffer = '\0';
	u32 index = 0;
	u32 y = 0;
	u32 x = 0;
	long cursor_pos = ftell(file);

	file = freopen(NULL, "rb", file);
	fseek(file, cursor_pos, SEEK_SET);

	while (fread(&buffer, sizeof(u8), 1, file)) {
		set_color_at(image, 0, y, x, buffer);
		for (u8 c = 1; c < image->number_of_channels; c++) {
			if (fread(&buffer, sizeof(u8), 1, file))
				set_color_at(image, c, y, x, buffer);
			else
				return;
		}
		index++;
		y = index / image->width;
		x = index % image->width;
	}
}

/// @brief A function used to read the values of pixels from an ASCII netpbm
/// file. Lines are read for as long as possible, after which numbers from the
/// extracted line are read for as long as possible in batches equal to the
/// number ofchannels of the image, updating the index at which the values
/// are stored after every batch.
/// @param file The file from which the values are read.
/// @param line A pointer to a string used for storing the lines read from the
/// file. The string at the address should be the string previously used to
/// store lines from load_image() for the sake of keeping lines in a single
/// variable.
/// @param image The image where the read values will be stored.
void read_ascii(FILE *file, char **line, image_t *image)
{
	u32 index = 0;
	u32 y = 0;
	u32 x = 0;
	char *token = NULL;

	while (!get_line(file, line)) {
		token = strtok((*line), DELIM);
		if (token) {
			image->channels[0]->matrix[y][x] = atoi(token);
			for (u8 c = 1; c < image->number_of_channels; c++) {
				token = strtok(NULL, DELIM);
				image->channels[c]->matrix[y][x] = atoi(token);
			}
			index++;
			y = index / image->width;
			x = index % image->width;

			while ((token = strtok(NULL, DELIM))) {
				image->channels[0]->matrix[y][x] = atoi(token);
				for (u8 c = 1; c < image->number_of_channels; c++) {
					token = strtok(NULL, DELIM);
					image->channels[c]->matrix[y][x] = atoi(token);
				}
				index++;
				y = index / image->width;
				x = index % image->width;
			}
		}
	}
}

/// @brief A function used for loading an image from a given path, into a
/// given image. All files are initially opened in ASCII reading for the headers
/// of netpbm images, being afterwards reopened, if needed, in binary reading
/// once the matrix of pixels is being parsed.
/// @param filename A string of the path where the image is located.
/// @param current_image A double pointer to an image used to set the address
/// for external use.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 load_image(char *filename, image_t **current_image)
{
	u8 state;
	u8 magic_number;
	u32 width;
	u32 height;
	bool needs_reopening = 0;
	char *line = NULL;
	char *tmp = NULL;
	image_t *image = NULL;

	if (*current_image)
		free_image(*current_image);
	*current_image = NULL;

	FILE *file = fopen(filename, "r");
	if (!file)
		return FILE_ERROR;

	state = get_line(file, &line);
	if (state) {
		fclose(file);
		return state;
	}

	magic_number = atoi(&line[1]);
	if (magic_number > 3)
		needs_reopening = 1;

	state = get_line(file, &line);
	if (state) {
		fclose(file);
		return state;
	}

	tmp = strtok(line, DELIM);
	width = atoi(tmp);
	tmp = strtok(NULL, DELIM);
	height = atoi(tmp);

	switch ((magic_number - 1) % 3 + 1) {
	case TWO_TONE:
		image = alloc_image(1, height, width, TWO_TONE);

		if (needs_reopening)
			read_binary(file, image);
		else
			read_ascii(file, &line, image);
		break;
	case GRAYSCALE:
		image = alloc_image(1, height, width, GRAYSCALE);
		if (get_line(file, &line))
			break;
		image->max_value = atoi(line);

		if (needs_reopening)
			read_binary(file, image);
		else
			read_ascii(file, &line, image);
		break;
	case COLORED:
		image = alloc_image(3, height, width, COLORED);
		if (get_line(file, &line))
			break;
		image->max_value = atoi(line);

		if (needs_reopening)
			read_binary(file, image);
		else
			read_ascii(file, &line, image);
		break;
	default:
		break;
	}

	free(line);
	fclose(file);
	*current_image = image;
	return SUCCESS;
}

/// @brief A function used for changing the current selection of a given image.
/// @param image The image whose selection will be changed.
/// @param y1 The new row coordinate of the top-left corner of the selection.
/// @param x1 The new column coordinate of the top-left corner of the selection.
/// @param y2 The new row coordinate of the bottom-right corner of the
/// seleection.
/// @param x2 The new column coordinate of the bottom-right corner of the
/// selection.
/// @param print_success A boolean used to determine if the success message
/// should be printed to STDOUT.
void image_select_area(image_t *image, long y1, long x1, long y2,
					   long x2, bool print_success)
{
	bool ok = TRUE;

	if (y1 < 0 || (u32)y1 > image->height ||
		x1 < 0 || (u32)x1 > image->width ||
		y2 < 0 || (u32)y2 > image->height ||
		x2 < 0 || (u32)x2 > image->width ||
		x1 == x2 || y1 == y2)
		ok = FALSE;

	if (!ok) {
		printf("Invalid set of coordinates\n");
		return;
	}

	if (x1 > x2)
		swap_long_int(&x1, &x2);

	if (y1 > y2)
		swap_long_int(&y1, &y2);

	image->selection[0][0] = y1;
	image->selection[0][1] = x1;
	image->selection[1][0] = y2 - 1;
	image->selection[1][1] = x2 - 1;

	if (print_success)
		printf("Selected %ld %ld %ld %ld\n", x1, y1, x2, y2);
}

/// @brief A function used to apply a filter to the selection of a given image.
/// @param target_image The image whose selection will be changed according to
/// the specified filter.
/// @param choice A string storing the name of the filter to be used.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 apply_to_image(image_t *target_image, char *choice)
{
	if (target_image->type == GRAYSCALE) {
		printf("Easy, Charlie Chaplin\n");
		return APPLY_ERROR;
	}

	int effect = -1;
	char filters[][MAX_CMD_SIZE] = {"EDGE", "SHARPEN", "BLUR", "GAUSSIAN_BLUR"};
	double kernel[3][3];

	effect = decode_enum(choice, 4, filters);
	switch (effect) {
	case UNKNOWN: {
		printf("APPLY parameter invalid\n");
		return INVALID_INPUT;
	}
	case EDGE: {
		double edge[3][3] = {{-1., -1., -1.},
							 {-1., 8., -1.},
							 {-1., -1., -1.}};
		memcpy(kernel, edge, sizeof(edge));
		break;
	}
	case SHARPEN: {
		double sharpen[3][3] = {{0., -1., 0.},
								{-1., 5., -1.},
								{0., -1., 0.}};
		memcpy(kernel, sharpen, sizeof(sharpen));
		break;
	}
	case BLUR: {
		double blur[3][3] = {{1. / 9., 1. / 9., 1. / 9.},
							 {1. / 9., 1. / 9., 1. / 9.},
							 {1. / 9., 1. / 9., 1. / 9.}};
		memcpy(kernel, blur, sizeof(blur));
		break;
	}
	case GAUSSIAN: {
		double gaussian[3][3] = {{1. / 16., 2. / 16., 1. / 16.},
								 {2. / 16., 4. / 16., 2. / 16.},
								 {1. / 16., 2. / 16., 1. / 16.}};
		memcpy(kernel, gaussian, sizeof(gaussian));
		break;
	}
	default:
		break;
	}

	return apply_kernel_to_image(target_image, kernel);
}

/// @brief A function that calculates the new value in a channel of a pixel
/// after a supplied kernel is applied to it.
/// @param kernel The 3x3 double matrix kernel/filter according to which
/// the effect is calculated.
/// @param target_image The image upon which the kernel acts.
/// @param c The channel whose value will change.
/// @param y The row coordinates of the desired pxiel.
/// @param x The column coordinates of the desired pixel.
/// @return The new value in the selected channel at the given coordinates.
double calculate_kernel_at_value(double kernel[3][3], image_t *target_image,
								 u8 c, u32 y, u32 x)
{
	double result = 0;
	for (s8 offset_y = -1; offset_y <= 1; offset_y++)
		for (s8 offset_x = -1; offset_x <= 1; offset_x++)
			result += kernel[offset_y + 1][offset_x + 1] *
					  get_color_at(target_image, c,
								   y + offset_y, x + offset_x);
	return result;
}

/// @brief A function used to apply a supplied kernel to the selection of a
/// given image. Pixels without enough neighbors (that is pixels at the boundry
/// of the image) will not be changed. A new image is created for the
/// application of the filter, which will store the new values of the selection.
/// This new image is then copied back into the original once using
/// copy_to_selection().
/// @param image The image whose selection will be changed according to
/// the specified filter.
/// @param kernel The 3x3 double matrix kernel/filter according to which
/// the effect is calculated.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 apply_kernel_to_image(image_t *image, double kernel[3][3])
{
	u32 x_min = image->selection[0][1];
	u32 x_max = image->selection[1][1];
	u32 y_min = image->selection[0][0];
	u32 y_max = image->selection[1][0];

	int height = image->selection[1][0] - image->selection[0][0] + 1;
	int width = image->selection[1][1] - image->selection[0][1] + 1;
	double result = 0;

	image_t *image_result = alloc_image(3, height, width, COLORED);
	if (!image_result)
		return MEM_ERROR;

	for (u32 y = y_min, result_y = 0; y <= y_max; y++, result_y++) {
		for (u32 x = x_min, result_x = 0; x <= x_max; x++, result_x++) {
			bool y_bounds = y > 0 && y < image->height - 1;
			bool x_bounds = x > 0 && x < image->width - 1;

			if (x_bounds && y_bounds) {
				for (u8 c = 0; c < image->number_of_channels; c++) {
					result = calculate_kernel_at_value(kernel, image, c, y, x);
					set_color_at(image_result, c, result_y, result_x,
								 clamp((int)round(result), 0, 255));
				}
			} else {
				for (u8 c = 0; c < image->number_of_channels; c++)
					set_color_at(image_result, c, result_y, result_x,
								 get_color_at(image, c, y, x));
			}
		}
	}

	copy_to_selection(image, image_result);
	free_image(image_result);
	return SUCCESS;
}

/// @brief A function which copies to the selection of dest the pixels of src.
/// @param dest The destination image whose selection will be replaced.
/// @param src The source image whose pixels will be used for replacement.
void copy_to_selection(image_t *dest, image_t *src)
{
	u32 x_min = dest->selection[0][1];
	u32 x_max = dest->selection[1][1];
	u32 y_min = dest->selection[0][0];
	u32 y_max = dest->selection[1][0];

	if (x_max - x_min + 1 != src->width ||
		y_max - y_min + 1 != src->height ||
		dest->number_of_channels != src->number_of_channels)
		return;

	for (u32 i = y_min, y = 0; i <= y_max; i++, y++)
		for (u32 j = x_min, x = 0; j <= x_max; j++, x++)
			for (u8 c = 0; c < dest->number_of_channels; c++)
				set_color_at(dest, c, i, j, get_color_at(src, c, y, x));

	if (dest->max_value < src->max_value)
		dest->max_value = src->max_value;
}

/// @brief A function used to rotate an entire image by 90 degrees. The function
/// will create a new image with the same size as the supplied one, will store
/// the rotated pixels in it, will free the original image, and replace it with
/// the newly created one.
/// @param image The image which will be rotated.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 rotate_image_in_place_by_90(image_t **image)
{
	u32 x_min = (*image)->selection[0][1];
	u32 x_max = (*image)->selection[1][1];
	u32 y_min = (*image)->selection[0][0];
	u32 y_max = (*image)->selection[1][0];

	image_t *rotated_image = NULL;
	rotated_image = alloc_image((*image)->number_of_channels,
								(*image)->width, (*image)->height,
								(*image)->type);
	if (!rotated_image)
		return MEM_ERROR;

	for (u32 y = y_min; y <= y_max; y++)
		for (u32 x = x_min; x <= x_max; x++)
			for (u8 c = 0; c < (*image)->number_of_channels; c++)
				set_color_at(rotated_image, c,
							 x, rotated_image->width - 1 - y,
							 get_color_at(*image, c, y, x));

	rotated_image->max_value = (*image)->max_value;
	free_image(*image);
	*image = rotated_image;
	return SUCCESS;
}

/// @brief A function used to rotate the square selection of an image in place
/// by 90 degrees. The function will create a new image with the size of the
/// selection, will store the rotated pixels in it, and will then copy the
/// values back into the original image using copy_to_selection().
/// @param image The image whose selection will be rotated.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 rotate_selection_in_place_by_90(image_t *image)
{
	u32 x_min = image->selection[0][1];
	u32 x_max = image->selection[1][1];
	u32 y_min = image->selection[0][0];
	u32 y_max = image->selection[1][0];
	u32 selection_size = image->selection[1][0] -
						 image->selection[0][0] + 1;
	u32 rotated_x = selection_size - 1, rotated_y = 0;
	image_t *rotated_image = alloc_image(image->number_of_channels,
										 selection_size, selection_size,
										 image->type);

	if (!rotated_image)
		return MEM_ERROR;

	for (u32 x = y_min; x <= y_max; x++, rotated_x--, rotated_y = 0)
		for (u32 y = x_min; y <= x_max; y++, rotated_y++)
			for (u8 c = 0; c < image->number_of_channels; c++)
				set_color_at(rotated_image, c, rotated_y, rotated_x,
							 get_color_at(image, c, x, y));

	copy_to_selection(image, rotated_image);
	free_image(rotated_image);
	return SUCCESS;
}

/// @brief A function used to rotate a given image by a supplied angle
/// (constrained to 0, 90, 180, and 270 degrees). The angle should be clamped
/// beforehand. Rotating more than 90 degrees happens iteratively, that is,
/// 180 degrees means rotating twice 90 degrees, and 270 degrees means rotating
/// thrice 90 degrees.
/// @param image The image that will be affected (either in its entirety or
/// only the selection if it is square).
/// @param angle The angle of the rotation.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 rotate_image(image_t **image, int angle)
{
	if (angle != 0 && angle != 90 && angle != 180 && angle != 270) {
		printf("Unsupported rotation angle\n");
		return INVALID_INPUT;
	}

	bool is_selected_all = ((*image)->selection[0][0] == 0 &&
							(*image)->selection[0][1] == 0 &&
							(*image)->selection[1][0] == (*image)->height - 1 &&
							(*image)->selection[1][1] == (*image)->width - 1);

	if (is_selected_all) {
		if (angle == 0)
			return SUCCESS;

		for (int i = 1; i <= angle / 90; i++)
			rotate_image_in_place_by_90(image);
	} else {
		if (((*image)->selection[1][0] - (*image)->selection[0][0] !=
			(*image)->selection[1][1] - (*image)->selection[0][1])) {
			printf("The selection must be square\n");
			return INVALID_SELECTION;
		}

		if (angle == 0)
			return SUCCESS;

		for (int i = 1; i <= angle / 90; i++)
			rotate_selection_in_place_by_90(*image);
	}
	return SUCCESS;
}

/// @brief A function used for equalizing a given image in place.
/// @param image The image to be equalized.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 equalize_image(image_t *image)
{
	u64 sum = 0;
	u64 area = image->height * image->width;
	u64 *histogram = image_histogram(image);

	if (!histogram)
		return MEM_ERROR;

	for (u32 y = 0; y < image->height; y++) {
		for (u32 x = 0; x < image->width; x++) {
			sum = 0;
			for (int val = 0; val <= image->channels[0]->matrix[y][x]; val++)
				sum += histogram[val];

			set_color_at(image, 0, y, x,
						 clamp((int)round(sum * 255. / area), 0, 255));
		}
	}

	free(histogram);
	return SUCCESS;
}

/// @brief A function used to crop a given image in place. For any image,
/// a new image is created in memory, with a height and width of the selection
/// of the passed image, containing the pixel information inside the selection.
/// The old image (before cropping) is freed automatically. After cropping,
/// selection of the new image is automatically assigned to the whole picture.
/// @param image The image which will be cropped based on its current selection.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 crop_image(image_t **image)
{
	u32 new_height = (*image)->selection[1][0] -
					 (*image)->selection[0][0] + 1;
	u32 new_width = (*image)->selection[1][1] -
					(*image)->selection[0][1] + 1;
	u8 max = 0;
	image_t *cropped_image = alloc_image((*image)->number_of_channels,
										 new_height, new_width,
										 (*image)->type);
	if (!cropped_image)
		return MEM_ERROR;

	for (u32 i = 0; i < new_height; i++) {
		for (u32 j = 0; j < new_width; j++) {
			for (u8 c = 0; c < (*image)->number_of_channels; c++) {
				u8 value = get_color_at(*image, c,
										(*image)->selection[0][0] + i,
										(*image)->selection[0][1] + j);
				set_color_at(cropped_image, c, i, j, value);

				if (cropped_image->channels[c]->matrix[i][j] > max)
					max = cropped_image->channels[c]->matrix[i][j];
			}
		}
	}

	cropped_image->max_value = max;

	free_image(*image);
	*image = cropped_image;
	return SUCCESS;
}

/// @brief A function used to determine the histogram of a given image.
/// @param image The image whose histogram will be determined.
/// @return An array of unsigned long integers of size 256, each element storing
/// the frequency of the value equal to its index.
u64 *image_histogram(image_t *image)
{
	u64 *histogram = calloc(256, sizeof(u64));
	if (!histogram)
		return NULL;

	for (u32 y = 0; y < image->height; y++)
		for (u32 x = 0; x < image->width; x++)
			histogram[image->channels[0]->matrix[y][x]]++;

	return histogram;
}

/// @brief A function used for displaying the histogram of a given image using
/// a limit number of stars and bins.
/// @param image The image whose histogram will be displayed.
/// @param stars The number of maximum stars to be used.
/// @param bins The number of bins (groups of consecutive values, powers of two)
/// that will be used.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 display_histogram(image_t *image, u32 stars, u32 bins)
{
	u64 *histogram = image_histogram(image);
	u64 *tmp = NULL;
	u64 partition_size = 256 / bins;
	u64 number_of_stars = 0;
	u64 max = 0;

	if (!histogram)
		return MEM_ERROR;

	for (u32 i = 0; i < bins; i++) {
		int val = 0;
		for (u32 j = 0; j < partition_size; j++)
			val += histogram[i * partition_size + j];
		histogram[i] = val;
	}

	tmp = realloc(histogram, bins * sizeof(u64));
	if (!tmp) {
		free(histogram);
		return MEM_ERROR;
	}
	histogram = tmp;

	for (u32 i = 0; i < bins; i++)
		if (histogram[i] > max)
			max = histogram[i];

	for (u32 i = 0; i < bins; i++) {
		number_of_stars = floor(stars * (float)histogram[i] / max);
		printf("%lu\t|\t", number_of_stars);
		for (u32 j = 0; j < number_of_stars; j++)
			printf("*");
		printf("\n");
	}

	free(histogram);
	return SUCCESS;
}

/// @brief A function used for saving a given image to a specified path in ASCII
/// or binary format. All files are initially opened in ASCII mode for the
/// header of the netpbm image, being afterwards reopened, if needed, in binary
/// writing once the matrix of pixels is being saved.
/// @param image The image which will be saved.
/// @param filename The path where the image will be saved (including its name).
/// @param ascii A boolean used to determine if the saving format will be ASCII
/// or binary.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 save_image_to_file(image_t *image, char *filename, bool ascii)
{
	FILE *file = fopen(filename, "w");
	char *line = malloc(3 * sizeof(char)),
		 *tmp = NULL;

	if (!file)
		return FILE_ERROR;

	if (!line) {
		fclose(file);
		return MEM_ERROR;
	}

	// Magic-word
	sprintf(line, "P%c", (char)(image->type + (ascii ? 0 : 3) + '0'));
	write_line(file, line, TRUE);

	tmp = realloc(line, (count_digits(image->height) + 1 +
				  count_digits(image->width) + 1) * sizeof(char));
	if (!line) {
		fclose(file);
		free(line);
		return MEM_ERROR;
	}

	// Dimensions
	line = tmp;
	sprintf(line, "%d %d", image->width, image->height);
	write_line(file, line, TRUE);

	// Maximum value (unless TWO_TONE)
	if (image->type != TWO_TONE) {
		tmp = realloc(line,
					  (count_digits(image->max_value) + 1) * sizeof(char));
		if (!tmp) {
			fclose(file);
			free(line);
			return MEM_ERROR;
		}
		line = tmp;
		sprintf(line, "%d", image->max_value);
		write_line(file, line, TRUE);
	}

	// Matrix of pixels
	save_image_pixels_to_file(file, image, &line, ascii);

	free(line);
	fclose(file);
	return SUCCESS;
}

u8 save_image_pixels_to_file(FILE *file, image_t *image, char **line,
							 bool ascii)
{
	if (ascii) {
		char *tmp = NULL;
		u64 max_line_length = 4 * image->width *
								   image->number_of_channels + 1;

		for (u32 y = 0; y < image->height; y++) {
			*line[0] = '\0';
			tmp = realloc(*line, max_line_length * sizeof(char));
			if (!tmp) {
				free(*line);
				fclose(file);
				return MEM_ERROR;
			}
			*line = tmp;

			for (u32 x = 0; x < image->width; x++)
				for (u8 c = 0; c < image->number_of_channels; c++)
					sprintf(*line + strlen(*line), "%d ",
							image->channels[c]->matrix[y][x]);

			write_line(file, *line, TRUE);
		}
	} else {
		for (u32 y = 0; y < image->height; y++)
			for (u32 x = 0; x < image->width; x++)
				for (u8 c = 0; c < image->number_of_channels; c++)
					fwrite((char *)&image->channels[c]->matrix[y][x], 1,
						   sizeof(char), file);
	}
	return SUCCESS;
}

/// @brief A function for setting the channel value of a given pixel for an
/// image.
/// @param image The image whose data will be changed.
/// @param channel The channel whose value will be changed.
/// @param y The row coordinate of the desired pixel.
/// @param x The column coordinate of the desired pixel.
/// @param value The new value.
void set_color_at(image_t *image, u8 channel, u32 y, u32 x,
				  u8 value)
{
	if (channel < image->number_of_channels)
		image->channels[channel]->matrix[y][x] = value;
}

/// @brief A function for retrieving the channel value of a given pixel from an
/// image.
/// @param image The image whose data will be retrieved.
/// @param channel The channel whose value will be retrieved.
/// @param y The row coordinate of the desired pixel.
/// @param x The column coordinate of the desired pixel.
/// @return The value of the desired pixel in the given channel.
u8 get_color_at(image_t *image, u8 channel, u32 y, u32 x)
{
	return image->channels[channel]->matrix[y][x];
}
