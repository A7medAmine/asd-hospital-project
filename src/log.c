#include "log.h"

#include <stdlib.h>

void log_init(LogList *log) {
    if (log == NULL) {
        return;
    }
    log->head = NULL;
    log->tail = NULL;
    log->count = 0;
}

void log_clear(LogList *log) {
    LogEntry *cur = NULL;
    LogEntry *next = NULL;
    if (log == NULL) {
        return;
    }
    cur = log->head;
    while (cur != NULL) {
        next = cur->next;
        free(cur);
        cur = next;
    }
    log_init(log);
}

Status log_add(LogList *log, LogEvent event, int patient_id, int detail) {
    LogEntry *entry = NULL;
    if (log == NULL || event < 0 || event >= EV_COUNT_EVENTS) {
        return STATUS_INVALID;
    }
    entry = (LogEntry *)malloc(sizeof(LogEntry));
    if (entry == NULL) {
        return STATUS_NO_MEMORY;
    }
    entry->at = time(NULL);
    entry->event = event;
    entry->patient_id = patient_id;
    entry->detail = detail;
    entry->next = NULL;

    if (log->tail == NULL) {
        log->head = entry;
        log->tail = entry;
    } else {
        log->tail->next = entry;
        log->tail = entry;
    }
    log->count++;
    return STATUS_OK;
}
