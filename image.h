#pragma once
#include "utils.h"
#include "matrix.h"

enum image_format {
	TWO_TONE = 1,
	GRAYSCALE = 2,
	COLORED = 3
};

enum kernel_effects {
	EDGE = 0,
	SHARPEN,
	BLUR,
	GAUSSIAN
};

typedef struct image_t {
	matrix_t **channels;
	u8 number_of_channels;
	u32 height, width;
	u32 selection[2][2];
	u8 max_value;
	enum image_format type;
} image_t;

void *free_image(image_t *image);

image_t *alloc_image(u16 number_of_channels,
					 u32 height, u32 width,
					 enum image_format type);

void read_binary(FILE *file, image_t *image);

void read_ascii(FILE *file, char **line, image_t *image);

u8 load_image(char *filename, image_t **current_image);

void image_select_area(image_t *image, long y1, long x1, long y2,
					   long x2, bool print_success);

u8 apply_to_image(image_t *targe_image, char *choice);

u8 apply_kernel_to_image(image_t *target_image, double kernel[3][3]);

double calculate_kernel_at_value(double kernel[3][3], image_t *target_image,
								 u8 c, u32 y, u32 x);

void copy_to_selection(image_t *dest, image_t *src);

u8 rotate_image(image_t **image, int angle);

u8 equalize_image(image_t *image);

u8 crop_image(image_t **image);

u64 *image_histogram(image_t *image);

u8 display_histogram(image_t *image, u32 stars, u32 bins);

u8 save_image_to_file(image_t *image, char *filename, bool ascii);

u8 save_image_pixels_to_file(FILE *file, image_t *image, char **line,
							 bool ascii);

void set_color_at(image_t *image, u8 channel, u32 y, u32 x,
				  u8 value);

u8 get_color_at(image_t *image, u8 channel, u32 y, u32 x);

u8 rotate_image_in_place_by_90(image_t **image);

u8 rotate_selection_in_place_by_90(image_t *image);
