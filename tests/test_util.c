#include "utest.h"
#include "util.h"

#include <stddef.h>

struct path_case {
    const char *in;
    int want;
};

#define N_CASES(arr) (sizeof(arr) / sizeof(*(arr)))

UTEST(util, is_valid_absolute_path)
{
    struct path_case cases[] = {
        {"/", 1},    {"/a", 1},    {"/a/", 1},
        {"/a/b", 1}, {"/a/b/", 1}, {"/./..", 1}, // syntactic only
        {"", 0},     {"a", 0},     {"a/b", 0},
        {"//", 0},   {"/a//b", 0}, {"./a", 0},
    };
    for (size_t i = 0; i < N_CASES(cases); i++) {
        EXPECT_EQ_MSG(cases[i].want, (int)is_valid_absolute_path(cases[i].in),
                      cases[i].in);
    }
}

UTEST(util, is_valid_relative_path)
{
    struct path_case cases[] = {
        {"a", 1}, {"a/", 1}, {"a/b", 1}, {"a/b/", 1}, {"..", 1},
        {"", 0},  {"/", 0},  {"/a", 0},  {"a//b", 0}, {"a//", 0},
    };
    for (size_t i = 0; i < N_CASES(cases); i++) {
        EXPECT_EQ_MSG(cases[i].want, (int)is_valid_relative_path(cases[i].in),
                      cases[i].in);
    }
}

UTEST(util, is_valid_child_path)
{
    struct path_case cases[] = {
        {"a", 1},       {"a/", 1},  {"./a", 1}, {"././a/", 1},
        {".hidden", 1}, {"..a", 1}, {"...", 1}, {"", 0},
        {".", 0},       {"..", 0},  {"./", 0},  {"../a", 0},
        {"./../a", 0},  {"/a", 0},  {"a/b", 0}, {"a//", 0},
    };
    for (size_t i = 0; i < N_CASES(cases); i++) {
        EXPECT_EQ_MSG(cases[i].want, (int)is_valid_child_path(cases[i].in),
                      cases[i].in);
    }
}

UTEST(util, is_valid_any_path_null)
{
    EXPECT_EQ(0, (int)is_valid_child_path(NULL));
    EXPECT_EQ(0, (int)is_valid_absolute_path(NULL));
    EXPECT_EQ(0, (int)is_valid_relative_path(NULL));
}
