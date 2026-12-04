#include "filecursor.h"
#include "cd_stack.h"
#include "util.h"

#include <asm-generic/errno-base.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

struct FileCursor {
    CDHistory history;
};

struct ChildrenIter {
    DIR *current;
};

// ============= static functions w.r.t this file ===================

static ChildrenIter children_iter_init(const char *);

static inline void children_iter_delete(ChildrenIter);

// ===================== init and delete ==========================

/** Create a new file cursor starting at the cwd */
FileCursor fc_init(void)
{
    // init initial stuffs
    FileCursor cursor =
        xcalloc(sizeof(struct FileCursor), "FileCursor::fc_init");

    // get the cwd
    size_t size = PATH_MAX;
    char *cwd = xcalloc(size, "FileCursor::fc_init");
    while (!getcwd(cwd, size)) {
        size *= 2;
        cwd = xcalloc(size, "FileCursor::fc_init");
    }

    // cd into the cwd
    cursor->history = cdhistory_init(cwd, strnlen(cwd, PATH_MAX));

    // cleanup and donzo
    free(cwd);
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
    chdir(cdhistory_view_current(cursor->history));
}

void fc_forward(FileCursor cursor)
{
    cdhistory_forward(cursor->history);
    chdir(cdhistory_view_current(cursor->history));
}

// ====================== cd operations ============================

static enum FCStatus fc_cd(FileCursor fc, const char *path)
{

    if (chdir(path) == 0) {
        if (path[0] != '/') { // relative path case, use cwd (pwd)
            // get the cwd and cd in cwd
            size_t size = PATH_MAX;
            char *cwd = xcalloc(size, "FileCursor::fc_init");
            while (!getcwd(cwd, size)) {
                size *= 2;
                cwd = xcalloc(size, "FileCursor::fc_init");
            }
            cdhistory_cd(fc->history, cwd, size);
            free(cwd);
        } else {
            cdhistory_cd(fc->history, path, strlen(path));
        }

        return FC_OK;
    }

    switch (errno) {
    case EACCES:
        return FC_ACCESS_DENIED;
    case ENOENT:
        return FC_PATH_NOT_EXIST;
    default:
        return FC_UNEXPECTED_ERROR;
    }
}

enum FCStatus fc_cd_relative(FileCursor fc, const char *path)
{
    if (!is_valid_relative_path(path))
        return FC_PATH_NOT_RELATIVE;

    return fc_cd(fc, path);
}

enum FCStatus fc_cd_child(FileCursor fc, const char *path)
{
    if (!is_valid_child_path(path))
        return FC_PATH_NOT_CHILD;

    return fc_cd(fc, path);
}

/** cd with absolute path */
enum FCStatus fc_cd_absolute(FileCursor fc, const char *path)
{
    if (!is_valid_absolute_path(path))
        return FC_PATH_NOT_ABSOLUTE;

    return fc_cd(fc, path);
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
ChildrenIter fc_children(FileCursor cursor)
{
    return children_iter_init(cdhistory_view_current(cursor->history));
}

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

// ========================= Children iter stuffs =======================

static ChildrenIter children_iter_init(const char *dir)
{
    ChildrenIter iter = xcalloc(sizeof(struct ChildrenIter),
                                "ChildrenIter::children_iter_init");
    iter->current = opendir(dir);
    if (!iter->current) {
        free(iter);
        return NULL;
    }
    return iter;
}

static inline void children_iter_delete(ChildrenIter iter)
{
    closedir(iter->current);
    free(iter);
}

enum ChildrenIterStatus children_iter_next(ChildrenIter iter,
                                           struct dirent **buf)
{
    if (buf == NULL)
        return CI_NULL_BUFFER;

    errno = 0;
    struct dirent *tmp = readdir(iter->current);
    if (!tmp) {
        int err = errno;
        children_iter_delete(iter);
        *buf = NULL;
        return err == 0 ? CI_END : CI_READ_FAIL;
    }

    *buf = xcalloc(sizeof(struct dirent), "ChildrenIter::children_iter_next");
    memcpy(*buf, tmp, tmp->d_reclen);

    return CI_OK;
}
