#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stddef.h>
#include "list.h"

typedef enum {
    LOAD_ISSUE_FIELD_COUNT = 0,
    LOAD_ISSUE_ID,
    LOAD_ISSUE_NAME,
    LOAD_ISSUE_TIME,
    LOAD_ISSUE_URGENCY,
    LOAD_ISSUE_SERVICE,
    LOAD_ISSUE_STATE,
    LOAD_ISSUE_SEQ,
    LOAD_ISSUE_LIST,
    LOAD_ISSUE_DUPLICATE,
    LOAD_ISSUE_STATE_MISMATCH,
    LOAD_ISSUE_LINE_TOO_LONG,
    LOAD_ISSUE_MEMORY,
    LOAD_ISSUE_COUNT
} LoadIssue;

typedef struct {
    size_t waiting_count;
    size_t history_count;
    size_t aux1_count;
    size_t aux2_count;
    size_t skipped;
    unsigned long seq;
    int minutes[URGENCY_MAX + 1];
    bool minutes_loaded;
} LoadReport;

typedef void (*StorageWarnFn)(int line, LoadIssue issue, void *user);

Status storage_save(const char *path,
                    const List *waiting,
                    const List *history,
                    const List *aux1,
                    const List *aux2,
                    unsigned long seq,
                    const int minutes[URGENCY_MAX + 1]);

Status storage_load(const char *path,
                    List *waiting,
                    List *history,
                    List *aux1,
                    List *aux2,
                    unsigned long *seq,
                    int minutes[URGENCY_MAX + 1],
                    LoadReport *report,
                    StorageWarnFn warn,
                    void *user);

#endif
