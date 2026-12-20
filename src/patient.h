#ifndef PATIENT_H
#define PATIENT_H

#include <stdbool.h>
#include <stddef.h>

#define PATIENT_NAME_MAX 63
#define PATIENT_ARRIVAL_STR_MAX 6
#define URGENCY_MIN 1
#define URGENCY_MAX 3
#define URGENCY_LEVELS 3
#define SERVICE_DISPLAY_MAX 24

typedef enum {
    SERVICE_CARDIOLOGIE = 0,
    SERVICE_PEDIATRIE,
    SERVICE_TRAUMATOLOGIE,
    SERVICE_NEUROLOGIE,
    SERVICE_RADIOLOGIE,
    SERVICE_GENERALE,
    SERVICE_COUNT
} Service;

typedef enum {
    STATE_ATTENTE = 0,
    STATE_CONSULTATION,
    STATE_TRAITE,
    STATE_COUNT
} State;

typedef struct {
    int id;
    char name[PATIENT_NAME_MAX + 1];
    int arrival_minutes;          /* 0..1439 */
    int urgency;                  /* 1..3 */
    Service service;
    State state;
    unsigned long seq;            /* monotonically increasing tiebreaker */
} Patient;

typedef enum {
    STATUS_OK = 0,
    STATUS_EMPTY,
    STATUS_NOT_FOUND,
    STATUS_DUPLICATE,
    STATUS_NO_MEMORY,
    STATUS_INVALID,
    STATUS_IO_ERROR,
    STATUS_CORRUPT,
    STATUS_ABORTED
} Status;

const char *patient_service_token(Service service);
bool patient_service_from_token(const char *token, Service *out);
const char *patient_state_token(State state);
bool patient_state_from_token(const char *token, State *out);
void patient_format_arrival(int minutes, char out[PATIENT_ARRIVAL_STR_MAX]);
bool patient_parse_arrival(const char *text, int *out_minutes);
bool patient_name_valid(const char *name);
bool patient_valid(const Patient *patient);
int patient_compare(const Patient *left, const Patient *right);

#endif
