#include "app.h"

#include <limits.h>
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

void undo_init(UndoStack *stack) {
    if (stack == NULL) {
        return;
    }
    stack->top = NULL;
    stack->count = 0;
}

void undo_clear(UndoStack *stack) {
    UndoRecord *cur = NULL;
    UndoRecord *next = NULL;
    if (stack == NULL) {
        return;
    }
    cur = stack->top;
    while (cur != NULL) {
        next = cur->next;
        free(cur);
        cur = next;
    }
    undo_init(stack);
}

Status undo_push(UndoStack *stack, const UndoRecord *record) {
    UndoRecord *node = NULL;
    if (stack == NULL || record == NULL) {
        return STATUS_INVALID;
    }
    node = (UndoRecord *)malloc(sizeof(UndoRecord));
    if (node == NULL) {
        return STATUS_NO_MEMORY;
    }
    *node = *record;
    node->next = stack->top;
    stack->top = node;
    stack->count++;
    return STATUS_OK;
}

bool undo_pop(UndoStack *stack, UndoRecord *out) {
    UndoRecord *node = NULL;
    if (stack == NULL || out == NULL || stack->top == NULL) {
        return false;
    }
    node = stack->top;
    *out = *node;
    stack->top = node->next;
    free(node);
    if (stack->count > 0) {
        stack->count--;
    }
    return true;
}

static int list_max_id_below_limit(const List *list) {
    const Node *cur = NULL;
    int max_id = 0;
    if (list == NULL) {
        return 0;
    }
    cur = list->head;
    while (cur != NULL) {
        if (cur->patient.id > max_id && cur->patient.id < INT_MAX) {
            max_id = cur->patient.id;
        }
        cur = cur->next;
    }
    return max_id;
}

void app_init(App *app) {
    if (app == NULL) {
        return;
    }
    list_init(&app->waiting);
    list_init(&app->history);
    list_init(&app->aux1);
    list_init(&app->aux2);
    app->seq = 0UL;
    app->next_id = 1;
    app->minutes[0] = 0;
    app->minutes[1] = 20;
    app->minutes[2] = 15;
    app->minutes[3] = 10;
    app->lang = LANG_FR;
    app->color = true;
    app->input_eof = false;
    undo_init(&app->undo);
    log_init(&app->log);
}

void app_destroy(App *app) {
    if (app == NULL) {
        return;
    }
    list_clear(&app->waiting);
    list_clear(&app->history);
    list_clear(&app->aux1);
    list_clear(&app->aux2);
    undo_clear(&app->undo);
    log_clear(&app->log);
    app->seq = 0UL;
    app->next_id = 1;
}

bool app_id_exists(const App *app, int id) {
    if (app == NULL) {
        return false;
    }
    if (list_contains_id(&app->waiting, id)) {
        return true;
    }
    if (list_contains_id(&app->history, id)) {
        return true;
    }
    if (list_contains_id(&app->aux1, id)) {
        return true;
    }
    if (list_contains_id(&app->aux2, id)) {
        return true;
    }
    return false;
}

int app_next_id(const App *app) {
    int start = 1;
    int candidate = 1;
    if (app == NULL) {
        return 1;
    }
    start = (app->next_id >= 1) ? app->next_id : 1;
    candidate = start;
    do {
        if (!app_id_exists(app, candidate)) {
            return candidate;
        }
        candidate = (candidate < INT_MAX) ? (candidate + 1) : 1;
    } while (candidate != start);
    return 0;
}

void app_record_id(App *app, int id) {
    if (app == NULL || id <= 0) {
        return;
    }
    if (app->next_id < 1) {
        app->next_id = 1;
    }
    if (id >= app->next_id && id < INT_MAX) {
        app->next_id = id + 1;
    }
}

void app_sync_next_id(App *app) {
    int max_id = 0;
    int m = 0;
    if (app == NULL) {
        return;
    }
    m = list_max_id_below_limit(&app->waiting);
    if (m > max_id) {
        max_id = m;
    }
    m = list_max_id_below_limit(&app->history);
    if (m > max_id) {
        max_id = m;
    }
    m = list_max_id_below_limit(&app->aux1);
    if (m > max_id) {
        max_id = m;
    }
    m = list_max_id_below_limit(&app->aux2);
    if (m > max_id) {
        max_id = m;
    }
    app->next_id = max_id + 1;
}
