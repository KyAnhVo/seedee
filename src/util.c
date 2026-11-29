#include "util.h"
#include <stdio.h>

// ====================== Util Functions ==========================

void *xcalloc(size_t size, const char *caller)
{
    void *mem = calloc(1, size);
    if (mem == NULL) {
        fprintf(stderr, "Memory allocation failed: %s\n", caller);
        exit(EXIT_FAILURE);
    }
    return mem;
}
