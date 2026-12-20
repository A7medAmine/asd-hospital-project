#include "advanced.h"

#include <stdlib.h>

#define IDSET_CAP 4099

typedef struct {
    int keys[IDSET_CAP];
    unsigned char used[IDSET_CAP];
} IdSet;

static unsigned id_hash(int id) {
    unsigned value = (unsigned)id;
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value % (unsigned)IDSET_CAP;
}

static void idset_init(IdSet *set) {
    size_t i = 0;
    for (i = 0; i < IDSET_CAP; i++) {
        set->keys[i] = 0;
        set->used[i] = 0;
    }
}

static bool idset_contains(const IdSet *set, int id) {
    unsigned idx = id_hash(id);
    unsigned start = idx;
    do {
        if (!set->used[idx]) {
            return false;
        }
        if (set->keys[idx] == id) {
            return true;
        }
        idx = (idx + 1U) % (unsigned)IDSET_CAP;
    } while (idx != start);
    return false;
}

static bool idset_add(IdSet *set, int id) {
    unsigned idx = id_hash(id);
    unsigned start = idx;
    do {
        if (!set->used[idx]) {
            set->used[idx] = 1;
            set->keys[idx] = id;
            return true;
        }
        if (set->keys[idx] == id) {
            return true;
        }
        idx = (idx + 1U) % (unsigned)IDSET_CAP;
    } while (idx != start);
    return false; /* Table full. */
}

static bool result_contains_id(const List *list, int id) {
    return list_contains_id(list, id);
}

Status list_split_levels(List *source, List *level_one, List *levels_two_three) {
    Node *current = NULL;
    Node *next = NULL;

    if (source == NULL || level_one == NULL || levels_two_three == NULL) {
        return STATUS_INVALID;
    }
    if (level_one == source || levels_two_three == source || level_one == levels_two_three) {
        return STATUS_INVALID;
    }
    if (level_one->head != NULL || levels_two_three->head != NULL) {
        return STATUS_INVALID;
    }
    if (source->head == NULL) {
        return STATUS_EMPTY;
    }

    current = source->head;
    while (current != NULL) {
        /* Keep next before re-linking the node. */
        next = current->next;
        current->next = NULL;

        if (current->patient.urgency == 1) {
            /* Reuse the existing cell in list1 (stable append). */
            list_append_node(level_one, current);
        } else {
            /* Reuse the existing cell in list2 (stable append). */
            list_append_node(levels_two_three, current);
        }
        current = next;
    }

    /* Source list is now empty; all cells were reused. */
    source->head = NULL;
    source->tail = NULL;
    source->count = 0;
    return STATUS_OK;
}

Status list_merge_sorted(List *first, List *second, List *result) {
    Node *a = NULL;
    Node *b = NULL;
    IdSet seen;
    bool seen_ready = true;

    if (first == NULL || second == NULL || result == NULL) {
        return STATUS_INVALID;
    }
    if (first == result || second == result || first == second) {
        return STATUS_INVALID;
    }
    if (result->head != NULL) {
        return STATUS_INVALID;
    }

    a = first->head;
    b = second->head;
    idset_init(&seen);

    while (a != NULL || b != NULL) {
        Node *pick = NULL;

        if (b == NULL || (a != NULL && patient_compare(&a->patient, &b->patient) <= 0)) {
            /* Take from first when it has priority or second is exhausted. */
            pick = a;
            a = a->next;
        } else {
            /* Take from second. */
            pick = b;
            b = b->next;
        }
        pick->next = NULL;

        {
            bool duplicate = false;
            if (seen_ready) {
                duplicate = idset_contains(&seen, pick->patient.id);
                if (!duplicate) {
                    if (!idset_add(&seen, pick->patient.id)) {
                        /* Fallback: fixed hash table full, use linear scan. */
                        seen_ready = false;
                        duplicate = result_contains_id(result, pick->patient.id);
                    }
                }
            } else {
                duplicate = result_contains_id(result, pick->patient.id);
            }

            if (duplicate) {
                /* Skip duplicate ID and free the skipped cell. */
                free(pick);
            } else {
                list_append_node(result, pick);
            }
        }
    }

    /* Both source lists were fully consumed. */
    first->head = NULL;
    first->tail = NULL;
    first->count = 0;
    second->head = NULL;
    second->tail = NULL;
    second->count = 0;
    return STATUS_OK;
}

Status list_kth_from_end(const List *list, size_t k, Patient *out) {
    const Node *fast = NULL;
    const Node *slow = NULL;
    size_t i = 0;

    if (list == NULL || out == NULL || k == 0) {
        return STATUS_INVALID;
    }
    if (list->head == NULL) {
        return STATUS_EMPTY;
    }

    fast = list->head;
    slow = list->head;

    /* Advance fast by k nodes. */
    for (i = 0; i < k; i++) {
        if (fast == NULL) {
            return STATUS_NOT_FOUND;
        }
        fast = fast->next;
    }

    /* Move both pointers until fast reaches NULL; slow is then k-th from end. */
    while (fast != NULL) {
        fast = fast->next;
        slow = slow->next;
    }

    *out = slow->patient;
    return STATUS_OK;
}

size_t list_remove_duplicates(List *list) {
    Node *current = NULL;
    Node *prev = NULL;
    size_t removed = 0;

    if (list == NULL) {
        return 0;
    }

    current = list->head;
    while (current != NULL) {
        bool duplicate = false;
        const Node *scan = list->head;

        /* Check whether an earlier node already has this ID (O(1) extra space). */
        while (scan != current) {
            if (scan->patient.id == current->patient.id) {
                duplicate = true;
                break;
            }
            scan = scan->next;
        }

        if (duplicate) {
            Node *next = current->next;
            /* Unlink current from middle/tail (head cannot be a duplicate). */
            if (prev != NULL) {
                prev->next = next;
            } else {
                list->head = next;
            }
            if (list->tail == current) {
                list->tail = prev;
            }
            free(current);
            if (list->count > 0) {
                list->count--;
            }
            removed++;
            current = next;
        } else {
            prev = current;
            current = current->next;
        }
    }

    return removed;
}
