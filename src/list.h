#ifndef LIST_H
#define LIST_H

#include <stdbool.h>
#include <stddef.h>
#include "patient.h"

typedef struct Node {
    Patient patient;
    struct Node *next;
} Node;

typedef struct {
    Node *head;
    Node *tail;
    size_t count;
} List;

void list_init(List *list);
void list_clear(List *list);
bool list_is_empty(const List *list);
size_t list_count(const List *list);
bool list_contains_id(const List *list, int id);
const Node *list_find_node(const List *list, int id);
Status list_insert_sorted(List *list, const Patient *patient);
Status list_insert_node_sorted(List *list, Node *node);
void list_append_node(List *list, Node *node);
Status list_append(List *list, const Patient *patient);
Status list_delete(List *list, int id);
Status list_delete_get(List *list, int id, Patient *out);
Status list_pop_head(List *list, Patient *out);
Status list_move_head_to(List *from, List *to, State new_state, Patient *out);
Status list_change_urgency(List *list, int id, int new_urgency, int *old_urgency);
Status list_set_state(List *list, int id, State state);
Status list_first_with_state(const List *list, State state, Patient *out);

#endif
