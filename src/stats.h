#ifndef STATS_H
#define STATS_H

#include <stddef.h>
#include "list.h"

typedef struct {
    size_t total_waiting;
    size_t per_level[URGENCY_MAX + 1];
    double percent[URGENCY_MAX + 1];
    size_t taken_in_charge;
    size_t in_consultation;
    size_t treated;
    size_t per_service_waiting[SERVICE_COUNT];
    size_t per_service_history[SERVICE_COUNT];
    size_t max_level_count;
    bool level_is_max[URGENCY_MAX + 1];
} Stats;

void stats_compute(const List *waiting, const List *history, Stats *out);

#endif
