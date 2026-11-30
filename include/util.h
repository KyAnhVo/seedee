#pragma once

#include <dirent.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

// ====================== Util Functions and Structs ==========================

/**
 * Allocates a chunk of zeroed out memory,
 * exit the program if allocation fails.
 * @param size The size of the allocated memory wanted
 * @param caller The caller (i.e. the function name)
 *
 * @return the address of the allocated memory chunk
 */
void *xcalloc(size_t, const char *);

/**
 * Checks if a string is a valid absolute path
 */
uint8_t is_valid_absolute_path(const char *);

/**
 * Checks if a string is a valid relative path
 */
uint8_t is_valid_relative_path(const char *);
