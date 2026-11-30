#pragma once

#include <dirent.h>
#include <stdint.h>
#include <sys/types.h>

// ==================== Structs and types =======================

enum FCStatus {
    FC_OK,

    // permission failure
    FC_PERMISSION,

    // cd operation failures
    FC_PATH_NOT_CHILD,
    FC_PATH_NOT_EXIST,
    FC_PATH_NOT_ABSOLUTE,
    FC_PATH_NOT_RELATIVE,
};

typedef struct ChildrenIter *ChildrenIter;

typedef struct FileCursor *FileCursor;

// ===================== init and delete ==========================

/** Create a new file cursor starting at the cwd */
FileCursor fc_init();

/** Delete a FileCursor object */
void fc_delete(FileCursor);

// ===================== cd stack operations =========================

/** Move the cursor back on the cd stack */
void fc_back(FileCursor);

/** Move the cursor forward on the cd stack */
void fc_forward(FileCursor);

// ====================== cd operations ============================

/** cd with relative path */
enum FCStatus fc_cd_relative(FileCursor, const char *);

/**
 * cd to a direct child (can be '.' (does nothing), '..'). Equivalent to
 * fc_cd_relative with strict checking
 */
enum FCStatus fc_cd_child(FileCursor, const char *);

/** cd with absolute path */
enum FCStatus fc_cd_absolute(FileCursor, const char *);

// ======================= Children file operations =========================

/**
 * returns the absolute path of the fc's current location
 *
 * @param fc The pointer to file cursor object we are dealing with
 * @param buf The pointer to the char* that is used to store the object.
 *
 * @note The user must free() the buffer after use.
 */
enum FCStatus fc_pwd(FileCursor, char **);

/** returns the iterator of the current working directory's children */
ChildrenIter fc_children(FileCursor);

// ======================= Metadata operations =======================

/**
 * returns the file permission of the current directory, all 12 bits
 *
 * @returns uint16_t The file permission, the 4 MSb's are irrelevant and is 0.
 */
mode_t fc_permission(FileCursor);
