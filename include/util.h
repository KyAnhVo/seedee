#pragma once

#include <dirent.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

// ========================== Allocation with error exit ====================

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
 * Reallocs then zero's the entire chunk of NEW memory.
 * Exit the program if reallocation fails.
 *
 * @param ptr The old pointer
 * @param elem_size The size of each element in the array
 * @param len The size of the old array
 * @param cap The capacity of the new array
 * @param caller The caller (i.e. function name)
 *
 * @return the address of the reallocated memory chunk
 */
void *xrecalloc(void *, size_t, size_t, size_t, const char *);

// =========================== Other stuffs ==================================

/**
 * Checks if a string is a valid absolute path
 *
 * Uses the rule: '/' ({path_middle_character}+ '/')* {path_middle_character}*
 */
uint8_t is_valid_absolute_path(const char *);

/**
 * Checks if a string is a valid relative path
 *
 * Uses the rule: {path_middle_char}+ ('/' {path_middle_char}+)* '/'?
 */
uint8_t is_valid_relative_path(const char *);

/**
 * Check if a string is a valid child path, syntactically.
 *
 * Uses the rule: './'* ({path_middle_char}+ - "..") '/'?
 *
 * @note suppose we are at /a1/a2/a3. This would not recognize that
 * "./../../a2/a3/../a3/child1" is actually a child, even though it is, since
 * this is not worth it to validate.
 */
uint8_t is_valid_child_path(const char *);
