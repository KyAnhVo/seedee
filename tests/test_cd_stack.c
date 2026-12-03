#include "utest.h"
#include "cd_stack.h"

#include <stdio.h>
#include <string.h>

#define INITIAL_PATH "/init"

struct cdhistory {
    CDHistory h;
};

UTEST_F_SETUP(cdhistory)
{
    utest_fixture->h = cdhistory_init(INITIAL_PATH, strlen(INITIAL_PATH));
    ASSERT_TRUE(utest_fixture->h != NULL);
}

UTEST_F_TEARDOWN(cdhistory)
{
    cdhistory_free(utest_fixture->h);
}

static CdHistoryStatus cd(CDHistory h, const char *p)
{
    return cdhistory_cd(h, p, strlen(p));
}

UTEST_F(cdhistory, rejects_non_absolute)
{
    CDHistory h = utest_fixture->h;
    EXPECT_EQ(CdHistoryStatus_NotAbsolutePath, cd(h, "a/b"));
    EXPECT_EQ(CdHistoryStatus_NotAbsolutePath,
              cdhistory_cd(h, NULL, 0));
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
}

UTEST_F(cdhistory, init_views_initial_path)
{
    CDHistory h = utest_fixture->h;
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));

    // Nothing before or after the initial entry
    cdhistory_back(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
    cdhistory_forward(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
}

UTEST(cdhistory_init, respects_len)
{
    CDHistory h = cdhistory_init("/abcdef", 3);
    ASSERT_TRUE(h != NULL);
    EXPECT_STREQ("/ab", cdhistory_view_current(h));
    cdhistory_free(h);
}

UTEST_F(cdhistory, cd_to_initial_path_is_noop)
{
    CDHistory h = utest_fixture->h;
    ASSERT_EQ(CdHistoryStatus_OK, cd(h, INITIAL_PATH));
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
}

UTEST_F(cdhistory, first_cd)
{
    CDHistory h = utest_fixture->h;
    ASSERT_EQ(CdHistoryStatus_OK, cd(h, "/a"));
    EXPECT_STREQ("/a", cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
}

UTEST_F(cdhistory, respects_path_len)
{
    CDHistory h = utest_fixture->h;
    ASSERT_EQ(CdHistoryStatus_OK, cdhistory_cd(h, "/abcdef", 3));
    EXPECT_STREQ("/ab", cdhistory_view_current(h));
}

UTEST_F(cdhistory, cd_same_path_is_noop)
{
    CDHistory h = utest_fixture->h;
    cd(h, "/a");
    cd(h, "/b");
    cd(h, "/b");
    cdhistory_back(h);
    EXPECT_STREQ("/a", cdhistory_view_current(h));
}

UTEST_F(cdhistory, back_and_forward_clamp)
{
    CDHistory h = utest_fixture->h;
    cd(h, "/a");
    cd(h, "/b");
    cd(h, "/c");

    cdhistory_back(h);
    EXPECT_STREQ("/b", cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ("/a", cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));

    cdhistory_forward(h);
    EXPECT_STREQ("/a", cdhistory_view_current(h));
    cdhistory_forward(h);
    EXPECT_STREQ("/b", cdhistory_view_current(h));
    cdhistory_forward(h);
    EXPECT_STREQ("/c", cdhistory_view_current(h));
    cdhistory_forward(h);
    EXPECT_STREQ("/c", cdhistory_view_current(h));
}

UTEST_F(cdhistory, cd_after_back_truncates_forward)
{
    CDHistory h = utest_fixture->h;
    cd(h, "/a");
    cd(h, "/b");
    cd(h, "/c");
    cdhistory_back(h);
    cdhistory_back(h);
    cd(h, "/d");

    EXPECT_STREQ("/d", cdhistory_view_current(h));
    cdhistory_forward(h);
    EXPECT_STREQ("/d", cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ("/a", cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));
    cdhistory_back(h);
    EXPECT_STREQ(INITIAL_PATH, cdhistory_view_current(h));

    // /b and /c must be gone
    cdhistory_forward(h);
    cdhistory_forward(h);
    EXPECT_STREQ("/d", cdhistory_view_current(h));
}

UTEST_F(cdhistory, overflow_evicts_oldest)
{
    CDHistory h = utest_fixture->h;
    char buf[32];
    const int total = CD_HISTORY_MAX + 45;

    for (int i = 0; i < total; i++) {
        snprintf(buf, sizeof buf, "/p%d", i);
        ASSERT_EQ(CdHistoryStatus_OK, cd(h, buf));
    }
    snprintf(buf, sizeof buf, "/p%d", total - 1);
    EXPECT_STREQ(buf, cdhistory_view_current(h));

    // Walk back past the start; should clamp at the oldest retained entry.
    // INITIAL_PATH has been evicted along with /p0../p44.
    for (int i = 0; i < CD_HISTORY_MAX + 10; i++)
        cdhistory_back(h);

    snprintf(buf, sizeof buf, "/p%d", total - CD_HISTORY_MAX);
    EXPECT_STREQ(buf, cdhistory_view_current(h));
}
