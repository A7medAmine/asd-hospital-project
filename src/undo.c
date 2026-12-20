#include "undo.h"

#include <stdlib.h>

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
