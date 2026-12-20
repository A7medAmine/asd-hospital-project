#include "list.h"

#include <stdlib.h>

void list_init(List *list) {
    if (list == NULL) {
        return;
    }
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
}

void list_clear(List *list) {
    Node *current = NULL;
    Node *next = NULL;
    if (list == NULL) {
        return;
    }
    current = list->head;
    while (current != NULL) {
        /* Save next before freeing the current cell. */
        next = current->next;
        free(current);
        current = next;
    }
    list_init(list);
}

bool list_is_empty(const List *list) {
    return list == NULL || list->head == NULL;
}

size_t list_count(const List *list) {
    if (list == NULL) {
        return 0;
    }
    return list->count;
}

bool list_contains_id(const List *list, int id) {
    return list_find_node(list, id) != NULL;
}

const Node *list_find_node(const List *list, int id) {
    const Node *current = NULL;
    if (list == NULL) {
        return NULL;
    }
    current = list->head;
    while (current != NULL) {
        if (current->patient.id == id) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static Node *list_find_node_mut(List *list, int id) {
    Node *current = NULL;
    if (list == NULL) {
        return NULL;
    }
    current = list->head;
    while (current != NULL) {
        if (current->patient.id == id) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static Status list_find_prev(List *list, int id, Node **prev_out, Node **node_out) {
    Node *prev = NULL;
    Node *current = NULL;

    if (list == NULL || prev_out == NULL || node_out == NULL) {
        return STATUS_INVALID;
    }
    *prev_out = NULL;
    *node_out = NULL;
    current = list->head;
    while (current != NULL) {
        if (current->patient.id == id) {
            *prev_out = prev;
            *node_out = current;
            return STATUS_OK;
        }
        prev = current;
        current = current->next;
    }
    return STATUS_NOT_FOUND;
}

static Node *node_create(const Patient *patient) {
    Node *node = (Node *)malloc(sizeof(Node));
    if (node == NULL) {
        return NULL;
    }
    node->patient = *patient;
    node->next = NULL;
    return node;
}

void list_append_node(List *list, Node *node) {
    if (list == NULL || node == NULL) {
        return;
    }
    node->next = NULL;
    if (list->tail == NULL) {
        /* Empty list: head and tail point to the same node. */
        list->head = node;
        list->tail = node;
    } else {
        /* Non-empty: link after tail and update tail. */
        list->tail->next = node;
        list->tail = node;
    }
    list->count++;
}

Status list_append(List *list, const Patient *patient) {
    Node *node = NULL;
    if (list == NULL || patient == NULL || !patient_valid(patient)) {
        return STATUS_INVALID;
    }
    node = node_create(patient);
    if (node == NULL) {
        return STATUS_NO_MEMORY;
    }
    list_append_node(list, node);
    return STATUS_OK;
}

Status list_insert_node_sorted(List *list, Node *node) {
    Node *prev = NULL;
    Node *current = NULL;

    if (list == NULL || node == NULL) {
        return STATUS_INVALID;
    }
    node->next = NULL;

    if (list->head == NULL) {
        /* Empty list: insert as the only element. */
        list->head = node;
        list->tail = node;
        list->count++;
        return STATUS_OK;
    }

    if (patient_compare(&node->patient, &list->head->patient) < 0) {
        /* New node has higher priority than head: insert at front. */
        node->next = list->head;
        list->head = node;
        list->count++;
        return STATUS_OK;
    }

    /* Traverse until we find the first node greater than the new node. */
    prev = list->head;
    current = list->head->next;
    while (current != NULL && patient_compare(&current->patient, &node->patient) <= 0) {
        prev = current;
        current = current->next;
    }

    /* Insert between prev and current (current may be NULL for tail case). */
    prev->next = node;
    node->next = current;
    if (current == NULL) {
        list->tail = node;
    }
    list->count++;
    return STATUS_OK;
}

Status list_insert_sorted(List *list, const Patient *patient) {
    Node *node = NULL;

    if (list == NULL || patient == NULL || !patient_valid(patient)) {
        return STATUS_INVALID;
    }
    if (list_contains_id(list, patient->id)) {
        return STATUS_DUPLICATE;
    }
    node = node_create(patient);
    if (node == NULL) {
        return STATUS_NO_MEMORY;
    }
    return list_insert_node_sorted(list, node);
}

Status list_delete_get(List *list, int id, Patient *out) {
    Node *prev = NULL;
    Node *node = NULL;
    Status st = STATUS_OK;

    if (list == NULL) {
        return STATUS_INVALID;
    }
    st = list_find_prev(list, id, &prev, &node);
    if (st != STATUS_OK) {
        return st;
    }

    if (out != NULL) {
        *out = node->patient;
    }

    if (prev == NULL) {
        /* Deleting the head node. */
        list->head = node->next;
        if (list->tail == node) {
            /* The list becomes empty. */
            list->tail = NULL;
        }
    } else {
        /* Deleting a middle or tail node. */
        prev->next = node->next;
        if (list->tail == node) {
            list->tail = prev;
        }
    }

    free(node);
    list->count--;
    return STATUS_OK;
}

Status list_delete(List *list, int id) {
    return list_delete_get(list, id, NULL);
}

Status list_pop_head(List *list, Patient *out) {
    Node *node = NULL;
    if (list == NULL) {
        return STATUS_INVALID;
    }
    if (list->head == NULL) {
        return STATUS_EMPTY;
    }
    node = list->head;
    if (out != NULL) {
        *out = node->patient;
    }
    /* Advance head; fix tail when the last element is removed. */
    list->head = node->next;
    if (list->head == NULL) {
        list->tail = NULL;
    }
    free(node);
    list->count--;
    return STATUS_OK;
}

Status list_move_head_to(List *from, List *to, State new_state, Patient *out) {
    Node *node = NULL;

    if (from == NULL || to == NULL) {
        return STATUS_INVALID;
    }
    if (from->head == NULL) {
        return STATUS_EMPTY;
    }

    /* Detach head from source list without freeing the cell. */
    node = from->head;
    from->head = node->next;
    if (from->head == NULL) {
        from->tail = NULL;
    }
    from->count--;

    if (out != NULL) {
        *out = node->patient;
        out->state = new_state;
    }
    node->patient.state = new_state;
    node->next = NULL;

    /* Append the reused node to destination list. */
    list_append_node(to, node);
    return STATUS_OK;
}

Status list_change_urgency(List *list, int id, int new_urgency, int *old_urgency) {
    Node *prev = NULL;
    Node *node = NULL;
    Status st = STATUS_OK;

    if (list == NULL) {
        return STATUS_INVALID;
    }
    if (new_urgency < URGENCY_MIN || new_urgency > URGENCY_MAX) {
        return STATUS_INVALID;
    }

    st = list_find_prev(list, id, &prev, &node);
    if (st != STATUS_OK) {
        return st;
    }
    if (old_urgency != NULL) {
        *old_urgency = node->patient.urgency;
    }
    if (node->patient.urgency == new_urgency) {
        return STATUS_OK;
    }

    /* Detach the existing cell (no free, no malloc). */
    if (prev == NULL) {
        /* Head case. */
        list->head = node->next;
    } else {
        /* Middle/tail case. */
        prev->next = node->next;
    }
    if (list->tail == node) {
        list->tail = prev;
    }
    list->count--;
    node->next = NULL;

    /* Update urgency but keep the original seq for FIFO stability. */
    node->patient.urgency = new_urgency;

    return list_insert_node_sorted(list, node);
}

Status list_set_state(List *list, int id, State state) {
    Node *node = NULL;
    if (list == NULL) {
        return STATUS_INVALID;
    }
    if (state < 0 || state >= STATE_COUNT) {
        return STATUS_INVALID;
    }
    node = list_find_node_mut(list, id);
    if (node == NULL) {
        return STATUS_NOT_FOUND;
    }
    node->patient.state = state;
    return STATUS_OK;
}

Status list_first_with_state(const List *list, State state, Patient *out) {
    const Node *current = NULL;
    if (list == NULL || out == NULL) {
        return STATUS_INVALID;
    }
    current = list->head;
    while (current != NULL) {
        if (current->patient.state == state) {
            *out = current->patient;
            return STATUS_OK;
        }
        current = current->next;
    }
    return STATUS_NOT_FOUND;
}
