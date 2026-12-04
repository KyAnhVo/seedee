#pragma once

#include <stddef.h>
#include <stdint.h>

/** This represents an absolute path */
typedef struct Path *Path;

/** Constructs a path from a string of a path */
Path path_from_str(const char *, size_t);

/** Returns the length of the path represented, without '\0' */
size_t path_len(Path);

/**
 * Construct a path that is from path `p` then use `cd s`
 *
 * @param p The original path
 * @param s The path string in the cd command. s can be relative or absolute.
 */
Path path_cd(Path, const char *);
