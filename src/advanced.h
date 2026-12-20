#ifndef ADVANCED_H
#define ADVANCED_H

#include <stddef.h>
#include "list.h"

Status list_split_levels(List *source, List *level_one, List *levels_two_three);
Status list_merge_sorted(List *first, List *second, List *result);
Status list_kth_from_end(const List *list, size_t k, Patient *out);
size_t list_remove_duplicates(List *list);

#endif
