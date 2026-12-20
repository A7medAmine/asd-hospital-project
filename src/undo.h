#ifndef UNDO_H
#define UNDO_H

#include <stdbool.h>
#include <stddef.h>
#include "patient.h"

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

void undo_init(UndoStack *stack);
void undo_clear(UndoStack *stack);
Status undo_push(UndoStack *stack, const UndoRecord *record);
bool undo_pop(UndoStack *stack, UndoRecord *out);

#endif
