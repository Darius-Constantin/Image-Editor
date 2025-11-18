#include "utils.h"

/// @brief A function for counting the digits of a number. If the input is 0,
/// it will return 1 digit. If the input is negative, the minus sign will be
/// counted.
/// @param n Number for which to count digits.
/// @return The number of digits (including the minus sign) which was found.
u32 count_digits(int n)
{
	unsigned int count = 1;
	if (n < 0)
		count++;
	n /= 10;
	while (n != 0) {
		count++;
		n /= 10;
	}
	return count;
}

/// @brief A function which returns true if the given string is an integer or
/// false if any non-digit character is present.
/// @param str String to be checked
/// @return bool
bool is_str_number(char *str)
{
	return (str) && count_digits(atoi((str))) == strlen((str));
}

int max(int a, int b)
{
	return (a < b ? b : a);
}

int clamp(int n, int min, int max)
{
	if (n < min)
		return min;
	if (n > max)
		return max;
	return n;
}

void swap_long_int(long *a, long *b)
{
	*a = *a ^ *b;
	*b = *a ^ *b;
	*a = *a ^ *b;
}

u16 clamp_angle(short int angle)
{
	if (angle % 360 == 0)
		return 0;
	if (angle < 0)
		return 360 + (angle % 360);
	if (angle > 360)
		return (angle % 360);
	return angle;
}

/// @brief A function for decoding
/// @param str The string compared to every element in the given list.
/// @param size The size of the given list.
/// @param list The array of names in a defined enumerator. The elements must
/// must be passed in the same order as the enum defines its elements, and must
/// start from 0 (thus, the values are practically indeces).
/// @return The index of the given string in the enumerator/list. If str was not
/// found in the enum, the function returns -1, and str is considered "UNKNOWN."
s8 decode_enum(char *str, u32 size, char list[][MAX_CMD_SIZE])
{
	unsigned int i = 0;
	if (!str)
		return -1;

	do {
		if (strcmp(str, list[i]) == 0)
			return i;
		i++;
	} while (i < size);

	return -1;
}

/// @brief A function used for getting the length of the current line in a file.
/// The cursor must always be at the beginning of a line for it to return the
/// correct value. The cursor is automatically returned to its initial position
/// after the function is completed.
/// @param file The file whose current line length is desired.
/// @return The length of the current line, including the new line character.
/// Returns 0 if EOF has been reached.
u32 get_current_line_length(FILE *file)
{
	int n = 0;
	int status = fgetc(file);
	if (status != EOF) {
		n++;
		if (status != '\n') {
			while ((status = fgetc(file)) != '\n' && status != EOF)
				n++;
			if (status == '\n')
				n++;
		}
		fseek(file, -n, SEEK_CUR);
	}
	return n;
}

/// @brief A function for reading an entire line from a given file. Comments
/// (lines starting with #) will always be skipped.
/// @param file The file used for reading.
/// @param line A pointer to a string where the line will be saved and used
/// externally.
/// @return The status code of the function, used for debugging unless it
/// completes successfully. For more details, read the status enumerator in
/// utils.h.
u8 get_line(FILE *file, char **line)
{
	unsigned int n = get_current_line_length(file);
	while ((fgetc(file) == '#')) {
		fseek(file, n - 1, SEEK_CUR);
		n = get_current_line_length(file);
	}

	if (n != 0) {
		fseek(file, -1, SEEK_CUR);

		if (*line) {
			char *tmp = NULL;
			tmp = realloc(*line, (n + 1) * sizeof(char));
			if (!tmp)
				return MEM_ERROR;
			*line = tmp;
		} else {
			*line = malloc((n + 1) * sizeof(char));
			if (!(*line))
				return MEM_ERROR;
		}

		fgets(*line, n + 1, file);
		return SUCCESS;
	}

	return FILE_END;
}

/// @brief A function for writing a line inside a given file.
/// @param file The file used for writing.
/// @param line The string which will be written in the given file.
/// @param newline A boolean used to determin if a new line should be appended
/// at the end of the line.
void write_line(FILE *file, char *line, bool newline)
{
	fputs(line, file);
	if (newline)
		fputs("\n", file);
}
