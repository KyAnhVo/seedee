#include "cd_stack.h"
#include "util.h"

#include <string.h>

struct CDHistory {
    char *stack[CD_HISTORY_MAX];
    size_t len, head;

    // Actual current view is `head - current_view`
    uint8_t current_view;
};

CDHistory cdhistory_init(const char *initial_path, size_t n)
{
    CDHistory h = (CDHistory)xcalloc(sizeof(struct CDHistory),
                                     "cdhistory::cdhistory_init");
    h->stack[0] = (char *)xcalloc(n + 1, "cdhistory::cdhistory_init");
    strncpy(h->stack[0], initial_path, n);
    h->len = 1;

    return h;
}

void cdhistory_free(CDHistory history)
{
    if (history == NULL)
        return;

    for (uint8_t i = 0; i < CD_HISTORY_MAX; i++) {
        free(history->stack[i]);
    }
    free(history);
}

static size_t slot(const CDHistory history, size_t back)
{
    return (history->head + CD_HISTORY_MAX - back) % CD_HISTORY_MAX;
}

CdHistoryStatus cdhistory_cd(CDHistory history, const char *path,
                             size_t path_len)
{
    if (path == NULL || path[0] != '/') {
        return CdHistoryStatus_NotAbsolutePath;
    }

    char *current_path = history->stack[slot(history, history->current_view)];
    if (strcmp(current_path, path) == 0)
        return CdHistoryStatus_OK; // touche, no changes

    // free all from view + 1 to current
    // i == head - view: [... i-1 i i+1 i+2 ...] -> [... i-1 i NULL NULL
    // ...]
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
    size_t next = (history->head + 1) % CD_HISTORY_MAX;
    free(history->stack[next]);
    char *p = xcalloc(path_len + 1, "CDHistory::cdhistory_cd");
    memcpy(p, path, path_len);
    history->stack[next] = p;
    history->head = next;
    if (history->len < CD_HISTORY_MAX)
        history->len++;

    return CdHistoryStatus_OK;
}

void cdhistory_back(CDHistory history)
{
    if (history->current_view + 1 < history->len)
        history->current_view += 1;
}

void cdhistory_forward(CDHistory history)
{
    if (history->current_view > 0)
        history->current_view -= 1;
}

const char *cdhistory_view_current(CDHistory history)
{
    return history
        ->stack[(history->head + CD_HISTORY_MAX - history->current_view) %
                CD_HISTORY_MAX];
}
