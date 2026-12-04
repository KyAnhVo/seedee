#define _DEFAULT_SOURCE // mkdtemp, realpath
#include "utest.h"
#include "filecursor.h"

#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/*
 * Every test runs inside a fresh temp tree:
 *
 *   <root>/
 *     a/
 *       b/
 *     file.txt
 *
 * fc_cd_* calls chdir(), so the fixture saves the process cwd in setup and
 * restores it in teardown to keep other tests isolated.
 */
struct fc {
    char saved_cwd[PATH_MAX];
    char root[PATH_MAX]; // canonical (realpath) temp dir
    FileCursor fc;
};

static void join(char *out, const char *a, const char *b)
{
    snprintf(out, PATH_MAX, "%s/%s", a, b);
}

UTEST_F_SETUP(fc)
{
    ASSERT_TRUE(getcwd(utest_fixture->saved_cwd, PATH_MAX) != NULL);

    char tmpl[] = "/tmp/seedee_fc_XXXXXX";
    ASSERT_TRUE(mkdtemp(tmpl) != NULL);
    ASSERT_TRUE(realpath(tmpl, utest_fixture->root) != NULL);

    char p[PATH_MAX];
    join(p, utest_fixture->root, "a");
    ASSERT_EQ(0, mkdir(p, 0755));
    join(p, utest_fixture->root, "a/b");
    ASSERT_EQ(0, mkdir(p, 0755));
    join(p, utest_fixture->root, "file.txt");
    FILE *f = fopen(p, "w");
    ASSERT_TRUE(f != NULL);
    fclose(f);

    ASSERT_EQ(0, chdir(utest_fixture->root));
    utest_fixture->fc = fc_init();
    ASSERT_TRUE(utest_fixture->fc != NULL);
}

UTEST_F_TEARDOWN(fc)
{
    if (utest_fixture->fc)
        fc_delete(utest_fixture->fc);

    EXPECT_EQ(0, chdir(utest_fixture->saved_cwd));

    // best-effort cleanup; restore perms in case a test chmod'ed something
    char p[PATH_MAX];
    join(p, utest_fixture->root, "a/b");
    chmod(p, 0755);
    rmdir(p);
    join(p, utest_fixture->root, "a");
    chmod(p, 0755);
    rmdir(p);
    join(p, utest_fixture->root, "file.txt");
    unlink(p);
    rmdir(utest_fixture->root);
}

/** Returns a malloc'd pwd; caller frees. */
static char *pwd(FileCursor fc)
{
    char *buf = NULL;
    if (fc_pwd(fc, &buf) != FC_OK)
        return NULL;
    return buf;
}

#define EXPECT_PWD(fcur, expected)                                             \
    do {                                                                       \
        char *got_ = pwd(fcur);                                                \
        ASSERT_TRUE(got_ != NULL);                                             \
        EXPECT_STREQ((expected), got_);                                        \
        free(got_);                                                            \
    } while (0)

// ============================ init / pwd ==============================

UTEST_F(fc, init_starts_at_cwd)
{
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

UTEST_F(fc, pwd_returns_independent_copy)
{
    char *a = pwd(utest_fixture->fc);
    char *b = pwd(utest_fixture->fc);
    ASSERT_TRUE(a != NULL);
    ASSERT_TRUE(b != NULL);
    EXPECT_NE(a, b);
    a[0] = 'X'; // mutating the copy must not affect the cursor
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
    free(a);
    free(b);
}

// ============================ fc_cd_absolute ==========================

UTEST_F(fc, cd_absolute_ok)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "a/b");
    EXPECT_EQ(FC_OK, fc_cd_absolute(utest_fixture->fc, target));
    EXPECT_PWD(utest_fixture->fc, target);
}

UTEST_F(fc, cd_absolute_rejects_relative)
{
    EXPECT_EQ(FC_PATH_NOT_ABSOLUTE, fc_cd_absolute(utest_fixture->fc, "a"));
    EXPECT_EQ(FC_PATH_NOT_ABSOLUTE, fc_cd_absolute(utest_fixture->fc, ""));
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

UTEST_F(fc, cd_absolute_not_exist)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "nope");
    EXPECT_EQ(FC_PATH_NOT_EXIST, fc_cd_absolute(utest_fixture->fc, target));
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

UTEST_F(fc, cd_absolute_into_file_fails)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "file.txt");
    EXPECT_NE(FC_OK, fc_cd_absolute(utest_fixture->fc, target));
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

UTEST_F(fc, cd_absolute_access_denied)
{
    if (geteuid() == 0)
        UTEST_SKIP("root bypasses directory permissions");

    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    ASSERT_EQ(0, chmod(target, 0000));
    EXPECT_EQ(FC_ACCESS_DENIED, fc_cd_absolute(utest_fixture->fc, target));
    chmod(target, 0755);
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

// ============================ fc_cd_relative ==========================

UTEST_F(fc, cd_relative_ok)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "a/b");
    EXPECT_EQ(FC_OK, fc_cd_relative(utest_fixture->fc, "a/b"));
    EXPECT_PWD(utest_fixture->fc, target);
}

UTEST_F(fc, cd_relative_trailing_slash)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    EXPECT_EQ(FC_OK, fc_cd_relative(utest_fixture->fc, "a/"));
    EXPECT_PWD(utest_fixture->fc, target);
}

UTEST_F(fc, cd_relative_dotdot_resolves)
{
    EXPECT_EQ(FC_OK, fc_cd_relative(utest_fixture->fc, "a/b"));
    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    EXPECT_EQ(FC_OK, fc_cd_relative(utest_fixture->fc, ".."));
    EXPECT_PWD(utest_fixture->fc, target);
}

UTEST_F(fc, cd_relative_rejects_absolute)
{
    EXPECT_EQ(FC_PATH_NOT_RELATIVE, fc_cd_relative(utest_fixture->fc, "/"));
    EXPECT_EQ(FC_PATH_NOT_RELATIVE,
              fc_cd_relative(utest_fixture->fc, utest_fixture->root));
    EXPECT_EQ(FC_PATH_NOT_RELATIVE, fc_cd_relative(utest_fixture->fc, ""));
    EXPECT_EQ(FC_PATH_NOT_RELATIVE, fc_cd_relative(utest_fixture->fc, "a//b"));
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

UTEST_F(fc, cd_relative_not_exist)
{
    EXPECT_EQ(FC_PATH_NOT_EXIST, fc_cd_relative(utest_fixture->fc, "nope"));
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

// Relative paths must resolve against the cursor's *viewed* location, even
// after fc_back moved the view without a cd.
UTEST_F(fc, cd_relative_after_back_resolves_from_view)
{
    EXPECT_EQ(FC_OK, fc_cd_relative(utest_fixture->fc, "a/b"));
    fc_back(utest_fixture->fc);
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);

    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    EXPECT_EQ(FC_OK, fc_cd_relative(utest_fixture->fc, "a"));
    EXPECT_PWD(utest_fixture->fc, target);
}

// ============================ fc_cd_child =============================

UTEST_F(fc, cd_child_ok)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    EXPECT_EQ(FC_OK, fc_cd_child(utest_fixture->fc, "a"));
    EXPECT_PWD(utest_fixture->fc, target);
}

UTEST_F(fc, cd_child_dot_prefix)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    EXPECT_EQ(FC_OK, fc_cd_child(utest_fixture->fc, "./a/"));
    EXPECT_PWD(utest_fixture->fc, target);
}

UTEST_F(fc, cd_child_rejects_non_child)
{
    FileCursor f = utest_fixture->fc;
    EXPECT_EQ(FC_PATH_NOT_CHILD, fc_cd_child(f, "a/b"));
    EXPECT_EQ(FC_PATH_NOT_CHILD, fc_cd_child(f, "../a"));
    EXPECT_EQ(FC_PATH_NOT_CHILD, fc_cd_child(f, utest_fixture->root));
    EXPECT_EQ(FC_PATH_NOT_CHILD, fc_cd_child(f, ""));
    EXPECT_PWD(f, utest_fixture->root);
}

UTEST_F(fc, cd_child_not_exist)
{
    EXPECT_EQ(FC_PATH_NOT_EXIST, fc_cd_child(utest_fixture->fc, "nope"));
    EXPECT_PWD(utest_fixture->fc, utest_fixture->root);
}

// ======================== fc_back / fc_forward ========================

UTEST_F(fc, back_forward_walk_history)
{
    FileCursor f = utest_fixture->fc;
    char a[PATH_MAX], ab[PATH_MAX];
    join(a, utest_fixture->root, "a");
    join(ab, utest_fixture->root, "a/b");

    ASSERT_EQ(FC_OK, fc_cd_child(f, "a"));
    ASSERT_EQ(FC_OK, fc_cd_child(f, "b"));
    EXPECT_PWD(f, ab);

    fc_back(f);
    EXPECT_PWD(f, a);
    fc_back(f);
    EXPECT_PWD(f, utest_fixture->root);
    fc_back(f); // clamps at oldest
    EXPECT_PWD(f, utest_fixture->root);

    fc_forward(f);
    EXPECT_PWD(f, a);
    fc_forward(f);
    EXPECT_PWD(f, ab);
    fc_forward(f); // clamps at newest
    EXPECT_PWD(f, ab);
}

UTEST_F(fc, failed_cd_does_not_touch_history)
{
    FileCursor f = utest_fixture->fc;
    ASSERT_EQ(FC_OK, fc_cd_child(f, "a"));
    fc_back(f);
    EXPECT_EQ(FC_PATH_NOT_EXIST, fc_cd_child(f, "nope"));

    // forward entry must survive the failed cd
    char a[PATH_MAX];
    join(a, utest_fixture->root, "a");
    fc_forward(f);
    EXPECT_PWD(f, a);
}

// ============================ fc_permission ===========================

UTEST_F(fc, permission_matches_stat)
{
    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    ASSERT_EQ(0, chmod(target, 0750));
    ASSERT_EQ(FC_OK, fc_cd_absolute(utest_fixture->fc, target));

    // header contract: only the 12 permission bits, upper 4 bits zero
    EXPECT_EQ((mode_t)0750, fc_permission(utest_fixture->fc));
}

UTEST_F(fc, permission_upper_bits_zero)
{
    mode_t m = fc_permission(utest_fixture->fc);
    EXPECT_EQ((mode_t)0, m & ~(mode_t)07777);
    EXPECT_NE((mode_t)0, m); // a dir we just created can't be 0000
}

// ===================== fc_children / children_iter_next ===============

UTEST_F(fc, children_lists_entries)
{
    ChildrenIter it = fc_children(utest_fixture->fc);
    ASSERT_TRUE(it != NULL);

    int saw_a = 0, saw_file = 0, saw_dot = 0, saw_dotdot = 0, n = 0;
    struct dirent *d = NULL;
    enum ChildrenIterStatus st;
    while ((st = children_iter_next(it, &d)) == CI_OK) {
        ASSERT_TRUE(d != NULL);
        if (!strcmp(d->d_name, "a"))
            saw_a++;
        else if (!strcmp(d->d_name, "file.txt"))
            saw_file++;
        else if (!strcmp(d->d_name, "."))
            saw_dot++;
        else if (!strcmp(d->d_name, ".."))
            saw_dotdot++;
        n++;
        free(d);
    }
    // iterator is freed by children_iter_next on non-OK status
    EXPECT_EQ(CI_END, st);
    EXPECT_TRUE(d == NULL);
    EXPECT_EQ(1, saw_a);
    EXPECT_EQ(1, saw_file);
    EXPECT_EQ(1, saw_dot);
    EXPECT_EQ(1, saw_dotdot);
    EXPECT_EQ(4, n);
}

UTEST_F(fc, children_follows_cd)
{
    ASSERT_EQ(FC_OK, fc_cd_child(utest_fixture->fc, "a"));
    ChildrenIter it = fc_children(utest_fixture->fc);
    ASSERT_TRUE(it != NULL);

    int saw_b = 0;
    struct dirent *d = NULL;
    while (children_iter_next(it, &d) == CI_OK) {
        if (!strcmp(d->d_name, "b"))
            saw_b = 1;
        EXPECT_STRNE("file.txt", d->d_name);
        free(d);
    }
    EXPECT_TRUE(saw_b);
}

UTEST_F(fc, children_null_when_unreadable)
{
    if (geteuid() == 0)
        UTEST_SKIP("root bypasses directory permissions");

    char target[PATH_MAX];
    join(target, utest_fixture->root, "a");
    ASSERT_EQ(FC_OK, fc_cd_absolute(utest_fixture->fc, target));
    ASSERT_EQ(0, chmod(target, 0000));
    EXPECT_TRUE(fc_children(utest_fixture->fc) == NULL);
    chmod(target, 0755);
}

UTEST_F(fc, children_iter_next_null_buffer)
{
    ChildrenIter it = fc_children(utest_fixture->fc);
    ASSERT_TRUE(it != NULL);
    EXPECT_EQ(CI_NULL_BUFFER, children_iter_next(it, NULL));

    // iterator is still alive after CI_NULL_BUFFER; drain it to free
    struct dirent *d = NULL;
    while (children_iter_next(it, &d) == CI_OK)
        free(d);
}
