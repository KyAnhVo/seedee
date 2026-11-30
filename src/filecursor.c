#include "filecursor.h"
#include "cd_stack.h"
#include "util.h"

#include <asm-generic/errno-base.h>
#include <linux/limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

struct FileCursor {
    CDHistory history;
};

// ===================== init and delete ==========================

/** Create a new file cursor starting at the cwd */
FileCursor fc_init()
{
    // init initial stuffs
    FileCursor cursor =
        xcalloc(sizeof(struct FileCursor), "FileCursor::fc_init");
    cursor->history = cdhistory_init();

    // get the cwd
    size_t size = PATH_MAX;
    char *cwd = xcalloc(size, "FileCursor::fc_init");
    while (!getcwd(cwd, size)) {
        size *= 2;
        cwd = xcalloc(size, "FileCursor::fc_init");
    }

    // cd into the cwd
    cdhistory_cd(cursor->history, cwd, strnlen(cwd, PATH_MAX));

    // donzo
    return cursor;
}

/** Delete a FileCursor object */
void fc_delete(FileCursor cursor)
{
    cdhistory_free(cursor->history);
    free(cursor);
}

// ===================== cd stack operations =========================

void fc_back(FileCursor cursor)
{
    cdhistory_back(cursor->history);
}

void fc_forward(FileCursor cursor)
{
    cdhistory_forward(cursor->history);
}

// ====================== cd operations ============================

enum FCStatus fc_cd_relative(FileCursor, const char *path)
{
    // TODO: implement fc_cd_relative
    return FC_OK;
}

enum FCStatus fc_cd_child(FileCursor, const char *child)
{
    // TODO: implement fc_cd_child
    return FC_OK;
}

/** cd with absolute path */
enum FCStatus fc_cd_absolute(FileCursor, const char *path)
{
    // TODO: implement fc_cd_absolute
    return FC_OK;
}

// ======================= Children file operations =========================

/**
 * returns the absolute path of the fc's current location
 *
 * @param fc The pointer to file cursor object we are dealing with
 * @param buf The pointer to the char* that is used to store the object.
 *
 * @note The user must free() the buffer after use.
 */
enum FCStatus fc_pwd(FileCursor cursor, char **buf)
{
    const char *cwd = cdhistory_view_current(cursor->history);
    const size_t len = strlen(cwd) + 1;
    *buf = (char *)xcalloc(len, "FileCursor::fc_pwd");
    snprintf(*buf, len, "%s", cwd);
    return FC_OK;
}

/** returns the iterator of the current working directory's children */
ChildrenIter fc_children(FileCursor cursor);

// ======================= Metadata operations =======================

/**
 * returns the file permission of the current directory, all 12 bits
 *
 * @returns uint16_t The file permission, the 4 MSb's are irrelevant and is 0.
 */
mode_t fc_permission(FileCursor cursor)
{
    struct stat st;
    if (!stat(cdhistory_view_current(cursor->history), &st)) {
        return 00000;
    }

    return st.st_mode;
}
