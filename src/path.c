#include "path.h"
#include "util.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct Path {
    // The string being represented
    char *s;

    // Len of the ptrs into s that states the sections
    size_t *ptrs;

    // Len of the path string, except '\0' at the end
    size_t len;

    // Amount of sections of the path. Does not count root.
    // e.g. /home/usrname/Projects will have 3 parts:
    // home, usrname, Projects. And depth == 3.
    size_t depth;
};

Path path_from_str(const char *s, size_t len)
{
    // validation stuffs
    if (!(is_valid_absolute_path(s) && len != 0))
        return NULL;

    struct Path *p = xcalloc(sizeof(struct Path), "Path::path_from_str");

    p->s = xcalloc(len + 1, "Path::path_from_str");
    memcpy(p->s, s, len);
    p->len = len;

    // iterate, add to ptrs
    p->ptrs = xcalloc(len * sizeof(*p->ptrs), "Path::path_from_str");

    // iterate and add until null
    size_t i = 0;
    while (p->s[i++] != '\0') {
        if (p->s[i - 1] == '/' && p->s[i] != '\0') {
            p->ptrs[p->depth] = i;
            p->depth += 1;
        }
    }

    return (Path)p;
}
