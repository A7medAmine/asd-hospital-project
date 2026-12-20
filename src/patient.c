#include "patient.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *SERVICE_TOKENS[SERVICE_COUNT] = {
    "CARDIOLOGIE",
    "PEDIATRIE",
    "TRAUMATOLOGIE",
    "NEUROLOGIE",
    "RADIOLOGIE",
    "GENERALE"
};

static const char *STATE_TOKENS[STATE_COUNT] = {
    "ATTENTE",
    "CONSULTATION",
    "TRAITE"
};

static bool ascii_ieq(const char *a, const char *b) {
    size_t i = 0;
    if (a == NULL || b == NULL) {
        return false;
    }
    while (a[i] != '\0' && b[i] != '\0') {
        char ca = (char)tolower((unsigned char)a[i]);
        char cb = (char)tolower((unsigned char)b[i]);
        if (ca != cb) {
            return false;
        }
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

const char *patient_service_token(Service service) {
    if (service < 0 || service >= SERVICE_COUNT) {
        return "INCONNU";
    }
    return SERVICE_TOKENS[service];
}

bool patient_service_from_token(const char *token, Service *out) {
    int i = 0;
    if (token == NULL || out == NULL) {
        return false;
    }
    for (i = 0; i < SERVICE_COUNT; i++) {
        if (ascii_ieq(token, SERVICE_TOKENS[i])) {
            *out = (Service)i;
            return true;
        }
    }
    return false;
}

const char *patient_state_token(State state) {
    if (state < 0 || state >= STATE_COUNT) {
        return "INCONNU";
    }
    return STATE_TOKENS[state];
}

bool patient_state_from_token(const char *token, State *out) {
    int i = 0;
    if (token == NULL || out == NULL) {
        return false;
    }
    for (i = 0; i < STATE_COUNT; i++) {
        if (ascii_ieq(token, STATE_TOKENS[i])) {
            *out = (State)i;
            return true;
        }
    }
    return false;
}

void patient_format_arrival(int minutes, char out[PATIENT_ARRIVAL_STR_MAX]) {
    int hour = 0;
    int min = 0;
    if (out == NULL) {
        return;
    }
    if (minutes < 0) {
        minutes = 0;
    }
    if (minutes > 1439) {
        minutes = 1439;
    }
    hour = minutes / 60;
    min = minutes % 60;
    (void)snprintf(out, PATIENT_ARRIVAL_STR_MAX, "%02d:%02d", hour, min);
}

bool patient_parse_arrival(const char *text, int *out_minutes) {
    char *end = NULL;
    long hour = 0;
    long minute = 0;
    size_t len = 0;

    if (text == NULL || out_minutes == NULL) {
        return false;
    }
    len = strlen(text);
    if (len != 5 || text[2] != ':') {
        return false;
    }
    if (!isdigit((unsigned char)text[0]) || !isdigit((unsigned char)text[1]) ||
        !isdigit((unsigned char)text[3]) || !isdigit((unsigned char)text[4])) {
        return false;
    }
    errno = 0;
    hour = strtol(text, &end, 10);
    if (errno != 0 || end == NULL || *end != ':') {
        return false;
    }
    errno = 0;
    minute = strtol(text + 3, &end, 10);
    if (errno != 0 || end == NULL || *end != '\0') {
        return false;
    }
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return false;
    }
    *out_minutes = (int)(hour * 60 + minute);
    return true;
}

bool patient_name_valid(const char *name) {
    size_t len = 0;
    size_t i = 0;
    bool has_non_space = false;

    if (name == NULL) {
        return false;
    }
    len = strlen(name);
    if (len == 0 || len > PATIENT_NAME_MAX) {
        return false;
    }
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c == ';' || c == '\n' || c == '\r') {
            return false;
        }
        if (c < 32 || c == 127) {
            return false;
        }
        if (!isspace(c)) {
            has_non_space = true;
        }
    }
    return has_non_space;
}

bool patient_valid(const Patient *patient) {
    if (patient == NULL) {
        return false;
    }
    if (patient->id <= 0) {
        return false;
    }
    if (!patient_name_valid(patient->name)) {
        return false;
    }
    if (patient->arrival_minutes < 0 || patient->arrival_minutes > 1439) {
        return false;
    }
    if (patient->urgency < URGENCY_MIN || patient->urgency > URGENCY_MAX) {
        return false;
    }
    if (patient->service < 0 || patient->service >= SERVICE_COUNT) {
        return false;
    }
    if (patient->state < 0 || patient->state >= STATE_COUNT) {
        return false;
    }
    if (patient->seq == 0UL) {
        return false;
    }
    return true;
}

int patient_compare(const Patient *left, const Patient *right) {
    if (left->urgency < right->urgency) {
        return -1;
    }
    if (left->urgency > right->urgency) {
        return 1;
    }
    if (left->seq < right->seq) {
        return -1;
    }
    if (left->seq > right->seq) {
        return 1;
    }
    if (left->id < right->id) {
        return -1;
    }
    if (left->id > right->id) {
        return 1;
    }
    return 0;
}
