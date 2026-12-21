#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>
#include "list.h"

typedef enum {
    LANG_FR = 0,
    LANG_EN,
    LANG_COUNT
} Lang;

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

typedef enum {
    UNDO_REGISTER = 0,
    UNDO_TAKE,
    UNDO_DELETE,
    UNDO_URGENCY,
    UNDO_FINISH,
    UNDO_SPLIT,
    UNDO_MERGE,
    UNDO_NONE
} UndoType;

typedef enum {
    UNDO_LOC_WAITING = 0,
    UNDO_LOC_HISTORY,
    UNDO_LOC_AUX1,
    UNDO_LOC_AUX2
} UndoLocation;

typedef struct UndoRecord {
    UndoType type;
    int patient_id;
    int old_urgency;
    UndoLocation location;
    Patient snapshot;
    struct UndoRecord *next;
} UndoRecord;

typedef struct {
    UndoRecord *top;
    size_t count;
} UndoStack;

typedef struct {
    List waiting;
    List history;
    List aux1;
    List aux2;
    unsigned long seq;
    int next_id;
    int minutes[URGENCY_MAX + 1];
    Lang lang;
    bool color;
    bool input_eof;
    UndoStack undo;
    LogList log;
} App;

void log_init(LogList *log);
void log_clear(LogList *log);
Status log_add(LogList *log, LogEvent event, int patient_id, int detail);

void undo_init(UndoStack *stack);
void undo_clear(UndoStack *stack);
Status undo_push(UndoStack *stack, const UndoRecord *record);
bool undo_pop(UndoStack *stack, UndoRecord *out);

void app_init(App *app);
void app_destroy(App *app);
bool app_id_exists(const App *app, int id);
int app_next_id(const App *app);
void app_record_id(App *app, int id);
void app_sync_next_id(App *app);

#endif
