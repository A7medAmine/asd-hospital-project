#ifndef LOG_H
#define LOG_H

#include <stddef.h>
#include <time.h>
#include "patient.h"

typedef enum {
    EV_REGISTER = 0,
    EV_TAKE,
    EV_DELETE,
    EV_URGENCY,
    EV_FINISH,
    EV_SPLIT,
    EV_MERGE,
    EV_DEDUPE,
    EV_SAVE,
    EV_LOAD,
    EV_UNDO,
    EV_DEMO,
    EV_CONFIG,
    EV_LANGUAGE,
    EV_COLOR,
    EV_SEARCH,
    EV_DISPLAY,
    EV_COUNT,
    EV_STATS,
    EV_KTH,
    EV_VISUALIZE,
    EV_HISTORY,
    EV_COUNT_EVENTS
} LogEvent;

typedef struct LogEntry {
    time_t at;
    LogEvent event;
    int patient_id;
    int detail;
    struct LogEntry *next;
} LogEntry;

typedef struct {
    LogEntry *head;
    LogEntry *tail;
    size_t count;
} LogList;

void log_init(LogList *log);
void log_clear(LogList *log);
Status log_add(LogList *log, LogEvent event, int patient_id, int detail);

#endif
