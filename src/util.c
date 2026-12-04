#include "util.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ====================== Util Functions ==========================

void *xcalloc(size_t size, const char *caller)
{
    void *mem = calloc(1, size);
    if (mem == NULL) {
        fprintf(stderr, "%s: Memory allocation failed\n", caller);
        exit(EXIT_FAILURE);
    }
    return mem;
}

void *xrecalloc(void *ptr, size_t elem_size, size_t len, size_t cap,
                const char *caller)
{
    // Failure cases:
    // - NULL ptr
    // - cap < len
    // - element size 0
    // - cap * elem_size overflow SIZE_MAX
    if (ptr == NULL || cap < len || elem_size == 0 ||
        cap > SIZE_MAX / elem_size) {
        fprintf(stderr, "%s: Memory reallocation failed\n", caller);
        exit(EXIT_FAILURE);
    }

    char *newptr = realloc(ptr, cap * elem_size);
    if (newptr == NULL) {
        fprintf(stderr, "%s: Memory reallocation failed\n", caller);
        exit(EXIT_FAILURE);
    }

    size_t filling_size = (cap - len) * elem_size;
    char *start_filling_addr = (char *)newptr + elem_size * len;
    memset(start_filling_addr, 0, filling_size);

    return newptr;
}

static uint8_t is_path_middle_character(char c)
{
    return c != '\0' && c != '/';
}

uint8_t is_valid_absolute_path(const char *s)
{

    // The rule is: '/' ({path_middle_character}+ '/')* {path_middle_character}*

    // modeling a DFA, with the following spec:
    //
    // entry: 1
    // (1, '/') -> 2
    // (2, {path_middle_char}) -> 3
    // (3, '/') -> 2
    // (3, {path_middle_char}) -> 3
    // Any other transition -> fail
    // Accept: 2, 3

    if (s == NULL)
        return 0;

    int i = 0;
    char c = s[i];
    int state = 1;

    for (;;) {
        switch (state) {
        case 1:
            if (c == '/')
                state = 2;
            else
                return 0;
            break;
        case 2:
            if (c == '\0')
                return 1;
            else if (is_path_middle_character(c))
                state = 3;
            else
                return 0;
            break;
        case 3:
            if (c == '\0')
                return 1;
            else if (c == '/')
                state = 2;
            else if (is_path_middle_character(c))
                state = 3;
            else
                return 0;
            break;
        default:
            return 0;
        }
        c = s[++i];
    }
}

uint8_t is_valid_relative_path(const char *s)
{
    // The rule is: {path_middle_char}+ ('/' {path_middle_char}+)* '/'?

    // modeling a DFA, with the following spec:
    //
    // entry: 1
    // (1, {path_middle_char}) -> 3
    // (2, {path_middle_char}) -> 3
    // (3, '/') -> 2
    // (3, {path_middle_char}) -> 3
    // Any other transition -> fail
    // Accept: 2, 3

    if (s == NULL)
        return 0;

    int i = 0;
    char c = s[i];
    int state = 1;

    for (;;) {
        switch (state) {
        case 1:
            if (is_path_middle_character(c))
                state = 3;
            else
                return 0;
            break;
        case 2:
            if (c == '\0')
                return 1;
            else if (is_path_middle_character(c))
                state = 3;
            else
                return 0;
            break;
        case 3:
            if (c == '\0')
                return 1;
            else if (c == '/')
                state = 2;
            else if (is_path_middle_character(c))
                state = 3;
            else
                return 0;
            break;
        default:
            return 0;
        }
        c = s[++i];
    }
}

uint8_t is_valid_child_path(const char *s)
{
    // Uses the rule: './'* ({path_middle_char}+ - "..") '/'?

    // States:
    // 1:
    //  - '.' -> 2
    //  -  PMC - '.' -> 4
    // 2:
    //  - '.' -> 3
    //  - PMC - '.' -> 4
    // 3:
    //  - PMC -> 4
    // 4:
    //  - PMC -> 4
    //  - '/' -> 5
    // 5:
    //  - (no transition)
    // Accept: 4, 5
    //
    // Note that, using the first while loop, we have established that
    // the './' subfix is impossible, hence we do not need to check for
    // it from state 2 with slash.

    if (s == NULL)
        return 0;
    while (s[0] == '.' && s[1] == '/')
        s += 2;

    int i = 0, state = 1;
    char c = s[i];
    for (;;) {
        switch (state) {
        case 1:
            if (c == '.') {
                state = 2;
            } else if (is_path_middle_character(c)) {
                state = 4;
            } else {
                return 0;
            }
            break;
        case 2:
            if (c == '.') {
                state = 3;
            } else if (is_path_middle_character(c)) {
                state = 4;
            } else {
                return 0;
            }
            break;
        case 3:
            if (is_path_middle_character(c)) {
                state = 4;
            } else {
                return 0;
            }
            break;
        case 4:
            if (is_path_middle_character(c)) {
                state = 4;
            } else if (c == '\0') {
                return 1;
            } else {
                state = 5;
            }
            break;
        case 5:
            return c == '\0';
            break;
        default:
            return 0;
        }

        c = s[++i];
    }
}
