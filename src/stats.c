#include "stats.h"

#include <string.h>

void stats_compute(const List *waiting, const List *history, Stats *out) {
    const Node *cur = NULL;
    int level = 0;
    int i = 0;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));

    if (waiting != NULL) {
        cur = waiting->head;
        while (cur != NULL) {
            out->total_waiting++;
            if (cur->patient.urgency >= URGENCY_MIN && cur->patient.urgency <= URGENCY_MAX) {
                out->per_level[cur->patient.urgency]++;
            }
            if (cur->patient.service >= 0 && cur->patient.service < SERVICE_COUNT) {
                out->per_service_waiting[cur->patient.service]++;
            }
            cur = cur->next;
        }
    }

    for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
        if (out->total_waiting > 0) {
            out->percent[level] = (double)out->per_level[level] * 100.0 / (double)out->total_waiting;
        } else {
            out->percent[level] = 0.0;
        }
    }

    out->max_level_count = 0;
    for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
        if (out->per_level[level] > out->max_level_count) {
            out->max_level_count = out->per_level[level];
        }
    }
    for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
        out->level_is_max[level] = (out->total_waiting > 0 && out->per_level[level] == out->max_level_count);
    }

    if (history != NULL) {
        cur = history->head;
        while (cur != NULL) {
            out->taken_in_charge++;
            if (cur->patient.state == STATE_CONSULTATION) {
                out->in_consultation++;
            } else if (cur->patient.state == STATE_TRAITE) {
                out->treated++;
            }
            if (cur->patient.service >= 0 && cur->patient.service < SERVICE_COUNT) {
                out->per_service_history[cur->patient.service]++;
            }
            cur = cur->next;
        }
    }
    (void)i;
}
