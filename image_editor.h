#pragma once
#include "utils.h"
#include "image.h"

enum command_list {
	LOAD = 0,
	SELECT,
	ROTATE,
	EQUALIZE,
	CROP,
	APPLY,
	HISTOGRAM,
	SAVE,
	EXIT
};

void exit_program(image_t *image);

void command_load(image_t **image, bool *loaded_once, char *argument);

void command_select(image_t *image, char *argument);

void command_rotate(image_t **target_image, char *argument);

void command_equalize(image_t *image);

void command_crop(image_t **image);

void command_apply(image_t *image, char *argument);

void command_histogram(image_t *image, char *argument);

void command_save(image_t *image, char *argument);

void command_exit(image_t *image, bool loaded_once, char *command);
