#include "util.h"
#include <stdio.h>
#include <string.h>

// ====================== Util Functions ==========================

void *xcalloc(size_t size, const char *caller)
{
    void *mem = calloc(1, size);
    if (mem == NULL) {
        fprintf(stderr, "Memory allocation failed: %s\n", caller);
        exit(EXIT_FAILURE);
    }
    return mem;
}

// ======================    CD History    ==========================

struct CDHistory *cdhistory_init()
{
    return xcalloc(sizeof(struct CDHistory), "cdhistory::cdhistory_init");
}

void cdhistory_free(struct CDHistory *history)
{
    if (history == NULL)
        return;

    for (uint8_t i = 0; i < CD_HISTORY_MAX; i++) {
        free(history->stack[i]);
    }
    free(history);
}

static size_t slot(const struct CDHistory *h, size_t back)
{
    return (h->head + CD_HISTORY_MAX - back) % CD_HISTORY_MAX;
}

CdHistoryStatus cdhistory_cd(struct CDHistory *history, const char *path,
                             size_t path_len)
{
    if (path == NULL || path[0] != '/') {
        return CdHistoryStatus_NotAbsolutePath;
    }

    // free all from view + 1 to current
    // i == head - view: [... i-1 i i+1 i+2 ...] -> [... i-1 i NULL NULL ...]
    for (size_t i = 0; i < history->current_view; i++) {
        size_t s = slot(history, i);
        free(history->stack[s]);
        history->stack[s] = NULL;
    }

    // set head to the current, reset len, reset view
    history->len -= history->current_view;
    history->head = slot(history, history->current_view);
    history->current_view = 0;

    // do the new path, then if len is not already max then increment.
    size_t next = history->len == 0 ? history->head
                                    : (history->head + 1) % CD_HISTORY_MAX;
    free(history->stack[next]);
    char *p = xcalloc(path_len + 1, "CDHistory::cdhistory_cd");
    memcpy(p, path, path_len);
    history->stack[next] = p;
    history->head = next;
    if (history->len < CD_HISTORY_MAX)
        history->len++;

    return CdHistoryStatus_OK;
}

void cdhistory_back(struct CDHistory *history)
{
    if (history->current_view + 1 < history->len)
        history->current_view += 1;
}

void cdhistory_forward(struct CDHistory *history)
{
    if (history->current_view > 0)
        history->current_view -= 1;
}

const char *cdhistory_view_current(struct CDHistory *history)
{
    return history
        ->stack[(history->head + CD_HISTORY_MAX - history->current_view) %
                CD_HISTORY_MAX];
}
