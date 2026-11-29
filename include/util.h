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
