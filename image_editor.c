#include "image_editor.h"

int main(void)
{
	bool loaded_once = FALSE;
	image_t *current_image = NULL;
	char command_list[][MAX_CMD_SIZE] = {"LOAD", "SELECT", "ROTATE",
										 "EQUALIZE", "CROP", "APPLY",
										 "HISTOGRAM", "SAVE", "EXIT"};
	char command[MAX_CMD_SIZE + 1] = { 0 };
	char *argument = NULL;

	do {
		fgets(command, MAX_CMD_SIZE + 1, stdin);
		argument = strtok(command, DELIM);
		switch (decode_enum(argument, 9, command_list)) {
		case UNKNOWN:
			printf("Invalid command\n");
			break;

		case LOAD:
			command_load(&current_image, &loaded_once, argument);
			break;

		case SELECT:
			command_select(current_image, argument);
			break;

		case ROTATE:
			command_rotate(&current_image, argument);
			break;

		case EQUALIZE:
			command_equalize(current_image);
			break;

		case CROP:
			command_crop(&current_image);
			break;

		case APPLY:
			command_apply(current_image, argument);
			break;

		case HISTOGRAM:
			command_histogram(current_image, argument);
			break;

		case SAVE:
			command_save(current_image, argument);
			break;

		case EXIT:
			command_exit(current_image, loaded_once, command);
			break;

		default:
			break;
		}
	} while ((strcmp(command, "EXIT") != 0));
	return 0;
}

/// @brief A function for gracefully exiting the program. Currently equivalent
/// to free_image but may be developed further when extra functionality is
/// added.
/// @param image The image which must be freed upon exiting.
void exit_program(image_t *image)
{
	free_image(image);
}

/// @brief A command for loading new images into memory. Automatically manages
/// memory in case an image already exists at a given location.
/// @param image Double pointer to an image where the new loaded image will be
/// loaded
/// @param loaded_once If an image is loaded, register that the program has
/// loaded at least one image.
/// @param argument Used to extract the path of the desired image.
void command_load(image_t **image, bool *loaded_once, char *argument)
{
	argument = strtok(NULL, DELIM);

	// If any more arguments were passed, invalidate the command.
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	if (load_image(argument, image) == SUCCESS) {
		printf("Loaded %s\n", argument);
		*loaded_once = TRUE;
	} else {
		printf("Failed to load %s\n", argument);
	}
}

/// @brief A command for setting the selection of a given image.
/// @param image The image for which the selection will be set.
/// @param argument A string used to determine if the ALL argument has been
/// passed and, otherwise, to extract the four coordinates of the selection.
void command_select(image_t *image, char *argument)
{
	long x1, y1, x2, y2;

	if (!image) {
		printf("No image loaded\n");
		return;
	}

	argument = strtok(NULL, DELIM);
	if (!argument) {
		printf("Invalid command\n");
		return;
	}

	if (!strcmp(argument, "ALL")) {
		if (strtok(NULL, DELIM)) {
			printf("Invalid command\n");
			return;
		}

		image_select_area(image, 0, 0,
						  image->height,
						  image->width, FALSE);
		printf("Selected ALL\n");
		return;
	}

	if (is_str_number(argument) == FALSE) {
		printf("Invalid command\n");
		return;
	}
	x1 = atoi(argument);

	argument = strtok(NULL, DELIM);
	if (is_str_number(argument) == FALSE) {
		printf("Invalid command\n");
		return;
	}
	y1 = atoi(argument);

	argument = strtok(NULL, DELIM);
	if (is_str_number(argument) == FALSE) {
		printf("Invalid command\n");
		return;
	}
	x2 = atoi(argument);

	argument = strtok(NULL, DELIM);
	if (is_str_number(argument) == FALSE) {
		printf("Invalid command\n");
		return;
	}
	y2 = atoi(argument);

	// If any more arguments were passed, invalidate the command.
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	image_select_area(image, y1, x1, y2, x2, TRUE);
}

/// @brief A command for rotating a given image.
/// @param target_image The image which must be rotated.
/// @param argument A string used to extract the angle of the rotation.
void command_rotate(image_t **target_image, char *argument)
{
	if (!(*target_image)) {
		printf("No image loaded\n");
		return;
	}

	argument = strtok(NULL, DELIM);
	if (!argument) {
		printf("Invalid command\n");
		return;
	}

	// If any more arguments were passed, invalidate the command.
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	short int original_angle =
	(count_digits(atoi(argument)) == strlen(argument) ?
	atoi(argument) : -1), angle = clamp_angle(original_angle);

	if (rotate_image(target_image, angle) == SUCCESS)
		printf("Rotated %hi\n", original_angle);
}

/// @brief A command for equalizing a given image.
/// @param image The image which must be equalized.
void command_equalize(image_t *image)
{
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	if (!image) {
		printf("No image loaded\n");
		return;
	}

	if (image->type == COLORED) {
		printf("Black and white image needed\n");
		return;
	}

	if (equalize_image(image) == SUCCESS)
		printf("Equalize done\n");
}

/// @brief A command for cropping a given image based on its current
/// selection.
/// @param image The image which will be cropped.
void command_crop(image_t **image)
{
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	if (!(*image)) {
		printf("No image loaded\n");
		return;
	}

	if (crop_image(image) == SUCCESS)
		printf("Image cropped\n");
}

/// @brief A command for applying various filters to the selection of an image.
/// @param image The image to which the filter will be applied.
/// @param argument A string used to extract the desired filter. For a list of
/// available filters, check image.h and apply_to_image() from image.c
void command_apply(image_t *image, char *argument)
{
	if (!image) {
		printf("No image loaded\n");
		return;
	}

	argument = strtok(NULL, DELIM);
	if (!argument) {
		printf("Invalid command\n");
		return;
	}

	// If any more arguments were passed, invalidate the command.
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	if (apply_to_image(image, argument) == SUCCESS)
		printf("APPLY %s done\n", argument);
}

/// @brief A command for displaying the histogram of a given image with a
/// specified number of stars and bins.
/// @param image The image whose histogram will be displayed.
/// @param argument A string used to extract two values: the numbers of stars
/// and bins, in this order.
void command_histogram(image_t *image, char *argument)
{
	unsigned int stars, bins;

	if (!image) {
		printf("No image loaded\n");
		return;
	}

	argument = strtok(NULL, DELIM);
	if (!argument) {
		printf("Invalid command\n");
		return;
	}
	stars = atoi(argument);

	argument = strtok(NULL, DELIM);
	if (!argument) {
		printf("Invalid command\n");
		return;
	}
	bins = atoi(argument);

	// If any more arguments were passed, invalidate the command.
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	if (image->type == COLORED) {
		printf("Black and white image needed\n");
		return;
	}

	display_histogram(image, stars, bins);
}

/// @brief A command for saving a given image.
/// @param image The image which will be saved.
/// @param argument A string used to extract the desired path and name of
/// the file.
void command_save(image_t *image, char *argument)
{
	argument = strtok(NULL, DELIM);
	if (!argument)
		return;

	char *filename = malloc((strlen(argument) + 1) * sizeof(char));
	if (!filename)
		return;
	strcpy(filename, argument);

	argument = strtok(NULL, DELIM);
	bool ascii = 0;
	if (argument) {
		ascii = (strcmp(argument, "ascii") ? 0 : 1);
		if (strtok(NULL, DELIM)) {
			printf("Invalid command\n");
			return;
		}
	}

	if (!image) {
		printf("No image loaded\n");
		return;
	}

	if (save_image_to_file(image, filename, ascii) == SUCCESS)
		printf("Saved %s\n", filename);

	free(filename);
}

/// @brief A command for potentially initiating the closing the program.
/// @param image Used to pass the image to exit_program to free the memory if
/// necessary.
/// @param loaded_once Checks if any image has been loaded previously. If true,
/// exit the program.
/// @param argument If loaded_once is passed as false, reset the last command to
/// an empty string to prevent main from finishing its do while loop.
void command_exit(image_t *image, bool loaded_once, char *command)
{
	if (strtok(NULL, DELIM)) {
		printf("Invalid command\n");
		return;
	}

	if (loaded_once) {
		if (!image)
			printf("No image loaded\n");
		exit_program(image);
	} else {
		command[0] = '\0';
		printf("No image loaded\n");
	}
}
