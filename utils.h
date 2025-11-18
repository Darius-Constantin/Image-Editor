#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#define u8 uint8_t
#define u16 uint16_t
#define u32 uint32_t
#define u64 uint64_t
#define s8 int8_t
#define s32 int32_t
#define bool u8

#define MAX_CMD_SIZE 64
#define DELIM  " \t\n"
#define TRUE 1
#define FALSE 0
#define UNKNOWN -1

enum status {
	SUCCESS = 0,
	NO_IMAGE,
	MEM_ERROR,
	FILE_ERROR,
	FILE_END,
	APPLY_ERROR,
	INVALID_INPUT,
	INVALID_SELECTION,
};

u32 count_digits(int n);

bool is_str_number(char *str);

int max(int a, int b);

int clamp(int n, int min, int max);

void swap_long_int(long *a, long *b);

u16 clamp_angle(short int angle);

s8 decode_enum(char *str, u32 size, char list[][MAX_CMD_SIZE]);

u32 get_current_line_length(FILE *file);

u8 get_line(FILE *file, char **line);

void write_line(FILE *file, char *line, bool newline);
