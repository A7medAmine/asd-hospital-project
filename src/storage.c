#include "storage.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_MAX_LEN 512
#define EXPECTED_HEADER "id;name;arrival;urgency;service;state;seq;list"
#define FILE_MAGIC "# URGENCES+ save v1"

static void trim_in_place(char *text) {
    size_t start = 0;
    size_t end = 0;
    size_t len = 0;
    if (text == NULL) {
        return;
    }
    len = strlen(text);
    while (start < len && isspace((unsigned char)text[start])) {
        start++;
    }
    end = len;
    while (end > start && isspace((unsigned char)text[end - 1])) {
        end--;
    }
    if (start > 0) {
        memmove(text, text + start, end - start);
    }
    text[end - start] = '\0';
}

static bool ascii_ieq_local(const char *a, const char *b) {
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

static bool parse_long_strict(const char *text, long min, long max, long *out) {
    char *end = NULL;
    long value = 0;
    if (text == NULL || out == NULL) {
        return false;
    }
    errno = 0;
    value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0') {
        return false;
    }
    if (value < min || value > max) {
        return false;
    }
    *out = value;
    return true;
}

static bool parse_ulong_strict(const char *text, unsigned long *out) {
    char *end = NULL;
    unsigned long value = 0;
    if (text == NULL || out == NULL) {
        return false;
    }
    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0') {
        return false;
    }
    *out = value;
    return true;
}

static size_t split_fields(char *line, char *fields[], size_t max_fields) {
    size_t count = 0;
    char *cursor = NULL;
    if (line == NULL || fields == NULL || max_fields == 0) {
        return 0;
    }
    fields[count++] = line;
    cursor = line;
    while (*cursor != '\0' && count < max_fields) {
        if (*cursor == ';') {
            *cursor = '\0';
            fields[count++] = cursor + 1;
        }
        cursor++;
    }
    if (*cursor != '\0') {
        /* Too many separators; count extra. */
        while (*cursor != '\0') {
            if (*cursor == ';') {
                count++;
            }
            cursor++;
        }
    }
    return count;
}

static void report_warn(StorageWarnFn warn, void *user, int line, LoadIssue issue) {
    if (warn != NULL) {
        warn(line, issue, user);
    }
}

static bool list_has_id_any(const List *a, const List *b, const List *c, const List *d, int id) {
    if (list_contains_id(a, id)) {
        return true;
    }
    if (list_contains_id(b, id)) {
        return true;
    }
    if (list_contains_id(c, id)) {
        return true;
    }
    if (list_contains_id(d, id)) {
        return true;
    }
    return false;
}

static Status write_rows(FILE *file, const List *list, char list_tag) {
    const Node *cur = NULL;
    char arrival[PATIENT_ARRIVAL_STR_MAX];

    if (file == NULL || list == NULL) {
        return STATUS_INVALID;
    }
    cur = list->head;
    while (cur != NULL) {
        int written = 0;
        patient_format_arrival(cur->patient.arrival_minutes, arrival);
        written = fprintf(file, "%d;%s;%s;%d;%s;%s;%lu;%c\n",
                          cur->patient.id,
                          cur->patient.name,
                          arrival,
                          cur->patient.urgency,
                          patient_service_token(cur->patient.service),
                          patient_state_token(cur->patient.state),
                          cur->patient.seq,
                          list_tag);
        if (written < 0) {
            return STATUS_IO_ERROR;
        }
        cur = cur->next;
    }
    return STATUS_OK;
}

static bool save_validate_list(const List *list) {
    const Node *cur = NULL;
    if (list == NULL) {
        return true;
    }
    cur = list->head;
    while (cur != NULL) {
        if (!patient_valid(&cur->patient)) {
            return false;
        }
        if (strchr(cur->patient.name, ';') != NULL) {
            return false;
        }
        cur = cur->next;
    }
    return true;
}

Status storage_save(const char *path,
                    const List *waiting,
                    const List *history,
                    const List *aux1,
                    const List *aux2,
                    unsigned long seq,
                    const int minutes[URGENCY_MAX + 1]) {
    FILE *file = NULL;
    Status st = STATUS_OK;

    if (path == NULL || waiting == NULL || history == NULL || aux1 == NULL || aux2 == NULL || minutes == NULL) {
        return STATUS_INVALID;
    }
    if (!save_validate_list(waiting) || !save_validate_list(history) ||
        !save_validate_list(aux1) || !save_validate_list(aux2)) {
        return STATUS_INVALID;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return STATUS_IO_ERROR;
    }

    if (fprintf(file, "%s\n", FILE_MAGIC) < 0 ||
        fprintf(file, "# seq=%lu\n", seq) < 0 ||
        fprintf(file, "# minutes=%d,%d,%d\n", minutes[1], minutes[2], minutes[3]) < 0 ||
        fprintf(file, "%s\n", EXPECTED_HEADER) < 0) {
        (void)fclose(file);
        return STATUS_IO_ERROR;
    }

    st = write_rows(file, waiting, 'W');
    if (st == STATUS_OK) {
        st = write_rows(file, history, 'H');
    }
    if (st == STATUS_OK) {
        st = write_rows(file, aux1, '1');
    }
    if (st == STATUS_OK) {
        st = write_rows(file, aux2, '2');
    }

    if (fclose(file) != 0) {
        return STATUS_IO_ERROR;
    }
    return st;
}

static bool parse_minutes_header(const char *line, int minutes[URGENCY_MAX + 1]) {
    long m1 = 0;
    long m2 = 0;
    long m3 = 0;
    char buf[LINE_MAX_LEN];
    char *p1 = NULL;
    char *p2 = NULL;
    char *p3 = NULL;

    if (line == NULL || minutes == NULL) {
        return false;
    }
    if (strncmp(line, "# minutes=", 10) != 0) {
        return false;
    }
    (void)snprintf(buf, sizeof(buf), "%s", line + 10);
    p1 = buf;
    p2 = strchr(p1, ',');
    if (p2 == NULL) {
        return false;
    }
    *p2 = '\0';
    p2++;
    p3 = strchr(p2, ',');
    if (p3 == NULL) {
        return false;
    }
    *p3 = '\0';
    p3++;
    if (!parse_long_strict(p1, 1, 600, &m1)) {
        return false;
    }
    if (!parse_long_strict(p2, 1, 600, &m2)) {
        return false;
    }
    if (!parse_long_strict(p3, 1, 600, &m3)) {
        return false;
    }
    minutes[1] = (int)m1;
    minutes[2] = (int)m2;
    minutes[3] = (int)m3;
    return true;
}

static bool parse_seq_header(const char *line, unsigned long *seq_out) {
    unsigned long seq = 0;
    if (line == NULL || seq_out == NULL) {
        return false;
    }
    if (strncmp(line, "# seq=", 6) != 0) {
        return false;
    }
    if (!parse_ulong_strict(line + 6, &seq)) {
        return false;
    }
    *seq_out = seq;
    return true;
}

static void list_take(List *dst, List *src) {
    *dst = *src;
    list_init(src);
}

static bool parse_list_tag(const char *token, char *out) {
    char c;
    if (token == NULL || out == NULL || token[0] == '\0') {
        return false;
    }
    c = (char)toupper((unsigned char)token[0]);
    if (token[1] == '\0' && (c == 'W' || c == 'H' || c == '1' || c == '2')) {
        *out = c;
        return true;
    }
    if (ascii_ieq_local(token, "L1")) {
        *out = '1';
        return true;
    }
    if (ascii_ieq_local(token, "L2")) {
        *out = '2';
        return true;
    }
    return false;
}

Status storage_load(const char *path,
                    List *waiting,
                    List *history,
                    List *aux1,
                    List *aux2,
                    unsigned long *seq,
                    int minutes[URGENCY_MAX + 1],
                    LoadReport *report,
                    StorageWarnFn warn,
                    void *user) {
    FILE *file = NULL;
    char line[LINE_MAX_LEN];
    int line_no = 0;
    bool header_seen = false;
    bool magic_seen = false;
    bool seq_seen = false;
    unsigned long seq_header = 0;
    unsigned long max_seq = 0;
    List tmp_waiting;
    List tmp_history;
    List tmp_aux1;
    List tmp_aux2;
    LoadReport local_report;
    int tmp_minutes[URGENCY_MAX + 1];

    if (path == NULL || waiting == NULL || history == NULL || aux1 == NULL || aux2 == NULL || seq == NULL || minutes == NULL) {
        return STATUS_INVALID;
    }

    list_init(&tmp_waiting);
    list_init(&tmp_history);
    list_init(&tmp_aux1);
    list_init(&tmp_aux2);
    memset(&local_report, 0, sizeof(local_report));
    tmp_minutes[1] = minutes[1];
    tmp_minutes[2] = minutes[2];
    tmp_minutes[3] = minutes[3];

    file = fopen(path, "r");
    if (file == NULL) {
        return STATUS_IO_ERROR;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *fields[8];
        size_t field_count = 0;
        size_t len = 0;
        bool too_long = false;
        long id_value = 0;
        long urgency_value = 0;
        unsigned long seq_value = 0;
        int arrival_minutes = 0;
        Service service = SERVICE_CARDIOLOGIE;
        State state = STATE_ATTENTE;
        char list_tag = 'W';
        Patient patient;
        Status st = STATUS_OK;

        line_no++;
        len = strlen(line);
        if (len > 0 && line[len - 1] != '\n' && !feof(file)) {
            too_long = true;
            /* Drain remainder of the overlong line. */
            while (fgets(line, sizeof(line), file) != NULL) {
                size_t l2 = strlen(line);
                if (l2 > 0 && line[l2 - 1] == '\n') {
                    break;
                }
            }
            report_warn(warn, user, line_no, LOAD_ISSUE_LINE_TOO_LONG);
            local_report.skipped++;
            continue;
        }

        (void)too_long;
        /* Trim CR/LF and outer spaces. */
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[len - 1] = '\0';
            len--;
        }
        trim_in_place(line);
        if (line[0] == '\0') {
            continue;
        }

        if (line[0] == '#') {
            if (strcmp(line, FILE_MAGIC) == 0) {
                magic_seen = true;
                continue;
            }
            if (strncmp(line, "# seq=", 6) == 0) {
                if (!parse_seq_header(line, &seq_header)) {
                    (void)fclose(file);
                    list_clear(&tmp_waiting);
                    list_clear(&tmp_history);
                    list_clear(&tmp_aux1);
                    list_clear(&tmp_aux2);
                    return STATUS_CORRUPT;
                }
                seq_seen = true;
                continue;
            }
            if (strncmp(line, "# minutes=", 10) == 0) {
                if (!parse_minutes_header(line, tmp_minutes)) {
                    (void)fclose(file);
                    list_clear(&tmp_waiting);
                    list_clear(&tmp_history);
                    list_clear(&tmp_aux1);
                    list_clear(&tmp_aux2);
                    return STATUS_CORRUPT;
                }
                local_report.minutes_loaded = true;
                continue;
            }
            /* Unknown comments are ignored. */
            continue;
        }

        if (!header_seen) {
            if (strcmp(line, EXPECTED_HEADER) == 0) {
                header_seen = true;
                continue;
            }
            (void)fclose(file);
            list_clear(&tmp_waiting);
            list_clear(&tmp_history);
            list_clear(&tmp_aux1);
            list_clear(&tmp_aux2);
            return STATUS_CORRUPT;
        }

        field_count = split_fields(line, fields, 8);
        if (field_count != 8) {
            report_warn(warn, user, line_no, LOAD_ISSUE_FIELD_COUNT);
            local_report.skipped++;
            continue;
        }

        trim_in_place(fields[0]);
        trim_in_place(fields[1]);
        trim_in_place(fields[2]);
        trim_in_place(fields[3]);
        trim_in_place(fields[4]);
        trim_in_place(fields[5]);
        trim_in_place(fields[6]);
        trim_in_place(fields[7]);

        if (!parse_long_strict(fields[0], 1, INT_MAX, &id_value)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_ID);
            local_report.skipped++;
            continue;
        }
        if (!patient_name_valid(fields[1])) {
            report_warn(warn, user, line_no, LOAD_ISSUE_NAME);
            local_report.skipped++;
            continue;
        }
        if (!patient_parse_arrival(fields[2], &arrival_minutes)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_TIME);
            local_report.skipped++;
            continue;
        }
        if (!parse_long_strict(fields[3], URGENCY_MIN, URGENCY_MAX, &urgency_value)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_URGENCY);
            local_report.skipped++;
            continue;
        }
        if (!patient_service_from_token(fields[4], &service)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_SERVICE);
            local_report.skipped++;
            continue;
        }
        if (!patient_state_from_token(fields[5], &state)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_STATE);
            local_report.skipped++;
            continue;
        }
        if (!parse_ulong_strict(fields[6], &seq_value) || seq_value == 0UL) {
            report_warn(warn, user, line_no, LOAD_ISSUE_SEQ);
            local_report.skipped++;
            continue;
        }
        if (!parse_list_tag(fields[7], &list_tag)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_LIST);
            local_report.skipped++;
            continue;
        }

        /* Validate state/list consistency. */
        if ((list_tag == 'W' || list_tag == '1' || list_tag == '2') && state != STATE_ATTENTE) {
            report_warn(warn, user, line_no, LOAD_ISSUE_STATE_MISMATCH);
            local_report.skipped++;
            continue;
        }
        if (list_tag == 'H' && state == STATE_ATTENTE) {
            report_warn(warn, user, line_no, LOAD_ISSUE_STATE_MISMATCH);
            local_report.skipped++;
            continue;
        }
        if (list_tag == '1' && urgency_value != 1) {
            report_warn(warn, user, line_no, LOAD_ISSUE_URGENCY);
            local_report.skipped++;
            continue;
        }
        if (list_tag == '2' && (urgency_value < 2 || urgency_value > 3)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_URGENCY);
            local_report.skipped++;
            continue;
        }

        if (list_has_id_any(&tmp_waiting, &tmp_history, &tmp_aux1, &tmp_aux2, (int)id_value)) {
            report_warn(warn, user, line_no, LOAD_ISSUE_DUPLICATE);
            local_report.skipped++;
            continue;
        }

        memset(&patient, 0, sizeof(patient));
        patient.id = (int)id_value;
        (void)snprintf(patient.name, sizeof(patient.name), "%s", fields[1]);
        patient.arrival_minutes = arrival_minutes;
        patient.urgency = (int)urgency_value;
        patient.service = service;
        patient.state = state;
        patient.seq = seq_value;

        if (list_tag == 'W') {
            st = list_insert_sorted(&tmp_waiting, &patient);
        } else if (list_tag == 'H') {
            st = list_append(&tmp_history, &patient);
        } else if (list_tag == '1') {
            st = list_insert_sorted(&tmp_aux1, &patient);
        } else {
            st = list_insert_sorted(&tmp_aux2, &patient);
        }
        if (st == STATUS_NO_MEMORY) {
            (void)fclose(file);
            list_clear(&tmp_waiting);
            list_clear(&tmp_history);
            list_clear(&tmp_aux1);
            list_clear(&tmp_aux2);
            return STATUS_NO_MEMORY;
        }
        if (st != STATUS_OK) {
            report_warn(warn, user, line_no, LOAD_ISSUE_DUPLICATE);
            local_report.skipped++;
            continue;
        }

        if (seq_value > max_seq) {
            max_seq = seq_value;
        }
    }

    if (ferror(file)) {
        (void)fclose(file);
        list_clear(&tmp_waiting);
        list_clear(&tmp_history);
        list_clear(&tmp_aux1);
        list_clear(&tmp_aux2);
        return STATUS_IO_ERROR;
    }
    (void)fclose(file);

    if (!header_seen) {
        /* A valid file must at least contain the header row. */
        list_clear(&tmp_waiting);
        list_clear(&tmp_history);
        list_clear(&tmp_aux1);
        list_clear(&tmp_aux2);
        if (magic_seen || seq_seen || local_report.minutes_loaded) {
            return STATUS_CORRUPT;
        }
        /* Empty or non-URGENCES file: treat as corrupt. */
        return STATUS_CORRUPT;
    }

    /* Commit: replace existing lists. */
    list_clear(waiting);
    list_clear(history);
    list_clear(aux1);
    list_clear(aux2);
    list_take(waiting, &tmp_waiting);
    list_take(history, &tmp_history);
    list_take(aux1, &tmp_aux1);
    list_take(aux2, &tmp_aux2);

    if (seq_seen) {
        *seq = (seq_header > max_seq) ? seq_header : max_seq;
    } else {
        *seq = max_seq;
    }
    if (local_report.minutes_loaded) {
        minutes[1] = tmp_minutes[1];
        minutes[2] = tmp_minutes[2];
        minutes[3] = tmp_minutes[3];
    }
    local_report.waiting_count = list_count(waiting);
    local_report.history_count = list_count(history);
    local_report.aux1_count = list_count(aux1);
    local_report.aux2_count = list_count(aux2);
    local_report.seq = *seq;
    local_report.minutes[1] = minutes[1];
    local_report.minutes[2] = minutes[2];
    local_report.minutes[3] = minutes[3];
    if (report != NULL) {
        *report = local_report;
    }
    return STATUS_OK;
}
