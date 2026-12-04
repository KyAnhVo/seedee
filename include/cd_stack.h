#pragma once

#include <dirent.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CD_HISTORY_MAX 255

typedef enum {
    CdHistoryStatus_OK,
    CdHistoryStatus_NotAbsolutePath,
} CdHistoryStatus;

/**
 * A cd stack is a stack of paths that the user have gone through in
 * the last CD_STACK_MAX cd's.
 *
 * The implementation is essentially a ring buffer, since we need to dispose of
 * the latest values in our CD list.
 */
typedef struct CDHistory *CDHistory;

/** Create a new cd stack */
CDHistory cdhistory_init(const char *, size_t);

/** Delete a cd stack */
void cdhistory_free(CDHistory);

/**
 * add a path into the buffer from the current viewed index. Delete all the
 * buffers after the view. Delete the earliest path if viewing the latest and
 * stack->len == CD_STACK_MAX.
 *
 * @param history The cd stack we are working with
 * @param path The absolute path we want to cd into
 * @param size The size of the absolute path, not accounting for '\0', so
 * strnlen/strlen is safe.
 *
 * @note cd-ing the current path does nothing.
 * @note push only after chdir/opendir succeeds.
 */
CdHistoryStatus cdhistory_cd(CDHistory, const char *, size_t);

/** move the view ptr back */
void cdhistory_back(CDHistory);

/** move the view ptr forward */
void cdhistory_forward(CDHistory);

/**
 * view the current path
 *
 * @note pleaseee do not change them
 */
const char *cdhistory_view_current(CDHistory);
