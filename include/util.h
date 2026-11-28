#include <dirent.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CD_HISTORY_MAX 255
#define MAX(a, b) ((a) > (b) ? (a) : (b))

// ====================== Util Functions and Structs ==========================

typedef enum {
    CdHistoryStatus_OK,
    CdHistoryStatus_NotAbsolutePath,
} CdHistoryStatus;

/**
 * Allocates a chunk of zeroed out memory,
 * exit the program if allocation fails.
 * @param size The size of the allocated memory wanted
 * @param caller The caller (i.e. the function name)
 *
 * @return the address of the allocated memory chunk
 */
void *xcalloc(size_t, const char *);

// ======================    CD Stack    ==========================

/**
 * A cd stack is a stack of paths that the user have gone through in
 * the last CD_STACK_MAX cd's.
 *
 * The implementation is essentially a ring buffer, since we need to dispose of
 * the latest values in our CD list.
 */
struct CDHistory {
    char *stack[CD_HISTORY_MAX];
    uint8_t len, head;

    // Actual current view is `head - current_view`
    uint8_t current_view;
};

/** Create a new cd stack */
struct CDHistory *cdhistory_init();

/** Delete a cd stack */
void cdhistory_free(struct CDHistory *);

/**
 * add a path into the buffer from the current viewed index. Delete all the
 * buffers after the view. Delete the earliest path if viewing the latest and
 * stack->len == CD_STACK_MAX.
 *
 * @param history The cd stack we are working with
 * @param path The absolute path we want to cd into
 * @param size The size of the absolute path
 *
 * @note cd-ing the current path does nothing.
 * @note push only after chdir/opendir succeeds.
 */
CdHistoryStatus cdhistory_cd(struct CDHistory *, const char *, size_t);

/** move the view ptr back */
void cdhistory_back(struct CDHistory *);

/** move the view ptr forward */
void cdhistory_forward(struct CDHistory *);

/**
 * view the current path
 *
 * @note pleaseee do not change them
 */
const char *cdhistory_view_current(struct CDHistory *);
