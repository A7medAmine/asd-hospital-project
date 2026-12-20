#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/advanced.h"
#include "../src/app.h"
#include "../src/list.h"
#include "../src/storage.h"

static Patient make_patient(int id, const char *name, const char *arrival, int urgency, Service service, unsigned long seq) {
    Patient p;
    memset(&p, 0, sizeof(p));
    p.id = id;
    (void)snprintf(p.name, sizeof(p.name), "%s", name);
    (void)patient_parse_arrival(arrival, &p.arrival_minutes);
    p.urgency = urgency;
    p.service = service;
    p.state = STATE_ATTENTE;
    p.seq = seq;
    return p;
}

static void assert_order(const List *list, const int *ids, size_t n, const char *label) {
    const Node *cur = NULL;
    size_t i = 0;
    assert(list != NULL);
    assert(list->count == n);
    cur = list->head;
    while (cur != NULL && i < n) {
        assert(cur->patient.id == ids[i]);
        cur = cur->next;
        i++;
    }
    assert(i == n);
    assert(cur == NULL);
    (void)printf("[PASS] %s\n", label);
}

static void test_priority_fifo(void) {
    List l;
    int expected[] = {2, 4, 3, 1, 5}; /* Sara, Lina, Amine, Ali, Yacine */
    list_init(&l);

    /* Registration order: Ali(3), Sara(1), Amine(2), Lina(1), Yacine(3) */
    { Patient _p = make_patient(1, "Ali Benali", "08:00", 3, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "Sara Mansouri", "08:05", 1, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "Amine Cherif", "08:10", 2, SERVICE_TRAUMATOLOGIE, 3); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(4, "Lina Haddad", "08:15", 1, SERVICE_NEUROLOGIE, 4); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(5, "Yacine Bouzid", "08:20", 3, SERVICE_RADIOLOGIE, 5); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }

    /* Expected output (names/urgency): Sara(1), Lina(1), Amine(2), Ali(3), Yacine(3) */
    assert_order(&l, expected, 5, "priority + FIFO (expected: Sara,Lina,Amine,Ali,Yacine)");

    list_clear(&l);
}

static void test_duplicate_rejection(void) {
    List l;
    Patient p1 = make_patient(10, "Test One", "09:00", 1, SERVICE_GENERALE, 1);
    Patient p2 = make_patient(10, "Test Two", "09:05", 2, SERVICE_GENERALE, 2);
    list_init(&l);
    assert(list_insert_sorted(&l, &p1) == STATUS_OK);
    assert(list_insert_sorted(&l, &p2) == STATUS_DUPLICATE);
    assert(list_count(&l) == 1);
    assert(list_contains_id(&l, 10));
    (void)printf("[PASS] duplicate rejection\n");
    list_clear(&l);
}

static void test_delete_head_middle_tail(void) {
    List l;
    Patient out;
    int ids_after_head[] = {2, 3};
    int ids_after_tail[] = {2};
    list_init(&l);
    { Patient _p = make_patient(1, "A", "08:00", 1, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "B", "08:10", 2, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "C", "08:20", 3, SERVICE_NEUROLOGIE, 3); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }

    /* Delete head */
    assert(list_delete_get(&l, 1, &out) == STATUS_OK);
    assert(out.id == 1);
    assert_order(&l, ids_after_head, 2, "delete head");

    /* Delete tail */
    assert(list_delete(&l, 3) == STATUS_OK);
    assert_order(&l, ids_after_tail, 1, "delete tail");

    /* Delete middle/single remaining case setup: rebuild */
    list_clear(&l);
    { Patient _p = make_patient(1, "A", "08:00", 1, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "B", "08:10", 2, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "C", "08:20", 3, SERVICE_NEUROLOGIE, 3); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    assert(list_delete(&l, 2) == STATUS_OK);
    {
        int ids_mid[] = {1, 3};
        assert_order(&l, ids_mid, 2, "delete middle");
    }

    /* Single element delete */
    list_clear(&l);
    { Patient _p = make_patient(9, "Solo", "09:00", 1, SERVICE_GENERALE, 1); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    assert(list_delete(&l, 9) == STATUS_OK);
    assert(l.head == NULL && l.tail == NULL && l.count == 0);
    (void)printf("[PASS] delete single element\n");

    /* Nonexistent */
    assert(list_delete(&l, 999) == STATUS_NOT_FOUND);
    (void)printf("[PASS] delete nonexistent ID\n");

    list_clear(&l);
}

static void test_change_urgency_reposition(void) {
    List l;
    int old_urgency = 0;
    list_init(&l);

    /* Ali id=1 urgency2 seq1, Sara id=2 urgency1 seq2, Amine id=3 urgency2 seq3
       Initial: Sara(1,seq2), Ali(2,seq1), Amine(2,seq3) */
    { Patient _p = make_patient(1, "Ali", "08:00", 2, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "Sara", "08:05", 1, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "Amine", "08:10", 2, SERVICE_TRAUMATOLOGIE, 3); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }

    /* Change Ali to urgency 1: keeps original seq=1, so should move before Sara(seq2). */
    assert(list_change_urgency(&l, 1, 1, &old_urgency) == STATUS_OK);
    assert(old_urgency == 2);
    {
        int exp[] = {1, 2, 3};
        assert_order(&l, exp, 3, "change urgency reposition (Ali moves to front with original seq)");
    }

    /* Change Ali back to urgency 3: moves to tail. */
    assert(list_change_urgency(&l, 1, 3, &old_urgency) == STATUS_OK);
    assert(old_urgency == 1);
    {
        int exp[] = {2, 3, 1};
        assert_order(&l, exp, 3, "change urgency reposition (Ali moves to end)");
    }

    /* Nonexistent */
    assert(list_change_urgency(&l, 999, 1, &old_urgency) == STATUS_NOT_FOUND);
    /* Invalid */
    assert(list_change_urgency(&l, 2, 9, &old_urgency) == STATUS_INVALID);
    (void)printf("[PASS] change urgency invalid cases\n");

    list_clear(&l);
}

static void test_split_stability(void) {
    List src, l1, l2;
    int e1[] = {2, 4};
    int e2[] = {1, 3, 5};
    list_init(&src);
    list_init(&l1);
    list_init(&l2);

    /* Sorted order: Sara(1), Lina(1), Ali(2), Amine(2), Yacine(3) */
    { Patient _p = make_patient(1, "Ali", "08:00", 2, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&src, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "Sara", "08:05", 1, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&src, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "Amine", "08:10", 2, SERVICE_TRAUMATOLOGIE, 3); assert(list_insert_sorted(&src, &_p) == STATUS_OK); }
    { Patient _p = make_patient(4, "Lina", "08:15", 1, SERVICE_NEUROLOGIE, 4); assert(list_insert_sorted(&src, &_p) == STATUS_OK); }
    { Patient _p = make_patient(5, "Yacine", "08:20", 3, SERVICE_RADIOLOGIE, 5); assert(list_insert_sorted(&src, &_p) == STATUS_OK); }

    assert(list_split_levels(&src, &l1, &l2) == STATUS_OK);
    assert(src.head == NULL && src.tail == NULL && src.count == 0);
    assert_order(&l1, e1, 2, "split list1 (level 1) stable");
    assert_order(&l2, e2, 3, "split list2 (levels 2-3) stable");

    /* Empty source */
    assert(list_split_levels(&src, &l1, &l2) == STATUS_INVALID); /* destinations not empty */
    list_clear(&l1);
    list_clear(&l2);
    assert(list_split_levels(&src, &l1, &l2) == STATUS_EMPTY);
    (void)printf("[PASS] split empty source\n");

    list_clear(&src);
    list_clear(&l1);
    list_clear(&l2);
}

static void test_merge_duplicates_and_empty(void) {
    List a, b, out;
    int expected[] = {1, 2, 3, 4};

    list_init(&a);
    list_init(&b);
    list_init(&out);

    /* a: 1 (N1), 3 (N2) */
    { Patient _p = make_patient(1, "A1", "08:00", 1, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&a, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "A3", "08:20", 2, SERVICE_GENERALE, 3); assert(list_insert_sorted(&a, &_p) == STATUS_OK); }

    /* b: 2 (N1), 3 (duplicate ID, N2), 4 (N3) */
    { Patient _p = make_patient(2, "B2", "08:10", 1, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&b, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "B3dup", "08:25", 2, SERVICE_GENERALE, 4); assert(list_insert_sorted(&b, &_p) == STATUS_OK); }
    { Patient _p = make_patient(4, "B4", "08:30", 3, SERVICE_RADIOLOGIE, 5); assert(list_insert_sorted(&b, &_p) == STATUS_OK); }

    assert(list_merge_sorted(&a, &b, &out) == STATUS_OK);
    assert(a.head == NULL && a.count == 0);
    assert(b.head == NULL && b.count == 0);
    assert_order(&out, expected, 4, "merge sorted with duplicate ID (kept first, freed duplicate)");
    /* Ensure kept record is the first encountered (from list a, seq 3) */
    assert(out.head->next->next->patient.seq == 3);
    (void)printf("[PASS] merge duplicate keeps first occurrence\n");
    list_clear(&out);

    /* Merge with empty list */
    list_init(&a);
    list_init(&b);
    list_init(&out);
    { Patient _p = make_patient(10, "X", "09:00", 1, SERVICE_GENERALE, 10); assert(list_insert_sorted(&a, &_p) == STATUS_OK); }
    assert(list_merge_sorted(&a, &b, &out) == STATUS_OK);
    {
        int exp[] = {10};
        assert_order(&out, exp, 1, "merge with empty second list");
    }
    list_clear(&out);

    list_init(&a);
    list_init(&b);
    list_init(&out);
    { Patient _p = make_patient(20, "Y", "09:00", 2, SERVICE_GENERALE, 20); assert(list_insert_sorted(&b, &_p) == STATUS_OK); }
    assert(list_merge_sorted(&a, &b, &out) == STATUS_OK);
    {
        int exp[] = {20};
        assert_order(&out, exp, 1, "merge with empty first list");
    }
    list_clear(&out);
}

static void test_kth_from_end(void) {
    List l;
    Patient out;
    list_init(&l);
    { Patient _p = make_patient(1, "A", "08:00", 1, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "B", "08:10", 2, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "C", "08:20", 3, SERVICE_NEUROLOGIE, 3); assert(list_insert_sorted(&l, &_p) == STATUS_OK); }

    /* k=1 => last */
    assert(list_kth_from_end(&l, 1, &out) == STATUS_OK);
    assert(out.id == 3);
    (void)printf("[PASS] kth from end k=1 (last) => id 3\n");

    /* k=n => first */
    assert(list_kth_from_end(&l, 3, &out) == STATUS_OK);
    assert(out.id == 1);
    (void)printf("[PASS] kth from end k=n (first) => id 1\n");

    /* middle */
    assert(list_kth_from_end(&l, 2, &out) == STATUS_OK);
    assert(out.id == 2);
    (void)printf("[PASS] kth from end k=2 => id 2\n");

    /* k>n */
    assert(list_kth_from_end(&l, 4, &out) == STATUS_NOT_FOUND);
    (void)printf("[PASS] kth from end k>n => NOT_FOUND\n");

    /* k=0 invalid */
    assert(list_kth_from_end(&l, 0, &out) == STATUS_INVALID);
    (void)printf("[PASS] kth from end k=0 => INVALID\n");

    /* empty */
    list_clear(&l);
    assert(list_kth_from_end(&l, 1, &out) == STATUS_EMPTY);
    (void)printf("[PASS] kth from end empty => EMPTY\n");

    list_clear(&l);
}

static void test_dedupe(void) {
    List l;
    size_t removed = 0;
    int expected[] = {1, 2, 3};
    list_init(&l);

    /* Manually build list with duplicates (bypass insert duplicate check) */
    { Patient _p = make_patient(1, "A", "08:00", 1, SERVICE_CARDIOLOGIE, 1); assert(list_append(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "B", "08:10", 2, SERVICE_PEDIATRIE, 2); assert(list_append(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(1, "A-dup", "08:15", 2, SERVICE_CARDIOLOGIE, 3); assert(list_append(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "C", "08:20", 3, SERVICE_NEUROLOGIE, 4); assert(list_append(&l, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "B-dup", "08:25", 3, SERVICE_PEDIATRIE, 5); assert(list_append(&l, &_p) == STATUS_OK); }

    removed = list_remove_duplicates(&l);
    assert(removed == 2);
    assert_order(&l, expected, 3, "dedupe keeps first occurrences (O(1) extra space)");
    assert(strcmp(l.head->patient.name, "A") == 0);
    assert(strcmp(l.head->next->patient.name, "B") == 0);
    (void)printf("[PASS] dedupe preserves first occurrence data\n");

    list_clear(&l);
}

static void test_save_load_round_trip(void) {
    List waiting, history, aux1, aux2;
    List w2, h2, a12, a22;
    LoadReport report;
    unsigned long seq = 5;
    unsigned long seq2 = 0;
    int minutes[4] = {0, 20, 15, 10};
    int minutes2[4] = {0, 1, 1, 1};
    const char *path = "tests/.roundtrip.csv";
    Status st;
    int exp_waiting[] = {2, 4, 1, 3, 5};
    int exp_history[] = {10};

    list_init(&waiting); list_init(&history); list_init(&aux1); list_init(&aux2);
    list_init(&w2); list_init(&h2); list_init(&a12); list_init(&a22);

    { Patient _p = make_patient(1, "Ali Benali", "08:00", 2, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&waiting, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "Sara Mansouri", "08:05", 1, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&waiting, &_p) == STATUS_OK); }
    { Patient _p = make_patient(3, "Amine Cherif", "08:10", 2, SERVICE_TRAUMATOLOGIE, 3); assert(list_insert_sorted(&waiting, &_p) == STATUS_OK); }
    { Patient _p = make_patient(4, "Lina Haddad", "08:15", 1, SERVICE_NEUROLOGIE, 4); assert(list_insert_sorted(&waiting, &_p) == STATUS_OK); }
    { Patient _p = make_patient(5, "Yacine Bouzid", "08:20", 3, SERVICE_RADIOLOGIE, 5); assert(list_insert_sorted(&waiting, &_p) == STATUS_OK); }

    {
        Patient hp = make_patient(10, "Patient Historique", "07:50", 1, SERVICE_GENERALE, 10);
        hp.state = STATE_TRAITE;
        assert(list_append(&history, &hp) == STATUS_OK);
    }

    st = storage_save(path, &waiting, &history, &aux1, &aux2, seq, minutes);
    assert(st == STATUS_OK);

    memset(&report, 0, sizeof(report));
    st = storage_load(path, &w2, &h2, &a12, &a22, &seq2, minutes2, &report, NULL, NULL);
    assert(st == STATUS_OK);
    assert(seq2 == 10);
    assert(minutes2[1] == 20 && minutes2[2] == 15 && minutes2[3] == 10);
    assert(report.waiting_count == 5);
    assert(report.history_count == 1);
    assert(report.skipped == 0);

    assert_order(&w2, exp_waiting, 5, "save/load round trip preserves waiting order");
    assert_order(&h2, exp_history, 1, "save/load round trip preserves history");
    assert(h2.head->patient.state == STATE_TRAITE);

    list_clear(&waiting); list_clear(&history); list_clear(&aux1); list_clear(&aux2);
    list_clear(&w2); list_clear(&h2); list_clear(&a12); list_clear(&a22);
    (void)remove(path);
    (void)printf("[PASS] save/load round trip\n");
}

static void test_corrupted_load(void) {
    const char *path = "tests/.corrupt.csv";
    FILE *f = NULL;
    List w, h, a1, a2;
    LoadReport report;
    unsigned long seq = 99;
    int minutes[4] = {0, 20, 15, 10};
    Status st;
    int expected[] = {1};

    list_init(&w); list_init(&h); list_init(&a1); list_init(&a2);
    /* Pre-fill waiting to prove failed load keeps data intact on corrupt header case below */
    { Patient _p = make_patient(1, "Keep", "08:00", 1, SERVICE_GENERALE, 1); assert(list_insert_sorted(&w, &_p) == STATUS_OK); }

    f = fopen(path, "w");
    assert(f != NULL);
    fputs("# URGENCES+ save v1\n", f);
    fputs("# seq=10\n", f);
    fputs("# minutes=20,15,10\n", f);
    fputs("id;name;arrival;urgency;service;state;seq;list\n", f);
    fputs("1;Bon Patient;08:00;1;CARDIOLOGIE;ATTENTE;1;W\n", f);
    fputs("BADLINE\n", f);
    fputs("2;Mauvaise Heure;99:99;2;PEDIATRIE;ATTENTE;2;W\n", f);
    fputs("1;Dup ID;08:10;2;PEDIATRIE;ATTENTE;3;W\n", f); /* duplicate ID */
    fputs("4;Mauvais Etat;08:20;2;PEDIATRIE;CONSULTATION;4;W\n", f);
    (void)fclose(f);

    memset(&report, 0, sizeof(report));
    st = storage_load(path, &w, &h, &a1, &a2, &seq, minutes, &report, NULL, NULL);
    assert(st == STATUS_OK);
    assert(report.waiting_count == 1);
    assert(report.skipped == 4);
    assert_order(&w, expected, 1, "corrupted lines skipped, valid lines loaded");
    (void)printf("[PASS] corrupted load skips bad lines (%zu skipped)\n", report.skipped);

    /* Missing file */
    st = storage_load("tests/no-such-file.csv", &w, &h, &a1, &a2, &seq, minutes, &report, NULL, NULL);
    assert(st == STATUS_IO_ERROR);
    /* existing list preserved (load failed before commit) */
    assert_order(&w, expected, 1, "missing file keeps current data intact");
    (void)printf("[PASS] missing file => IO_ERROR, data kept\n");

    /* Corrupted header */
    f = fopen(path, "w");
    assert(f != NULL);
    fputs("not a valid header\n", f);
    (void)fclose(f);
    st = storage_load(path, &w, &h, &a1, &a2, &seq, minutes, &report, NULL, NULL);
    assert(st == STATUS_CORRUPT);
    assert_order(&w, expected, 1, "corrupt header keeps current data intact");
    (void)printf("[PASS] corrupt header => CORRUPT, data kept\n");

    list_clear(&w); list_clear(&h); list_clear(&a1); list_clear(&a2);
    (void)remove(path);
}

static void test_take_charge_and_history(void) {
    List waiting, history;
    Patient out;
    int expected_history[] = {2};

    list_init(&waiting);
    list_init(&history);
    { Patient _p = make_patient(1, "Ali", "08:00", 2, SERVICE_CARDIOLOGIE, 1); assert(list_insert_sorted(&waiting, &_p) == STATUS_OK); }
    { Patient _p = make_patient(2, "Sara", "08:05", 1, SERVICE_PEDIATRIE, 2); assert(list_insert_sorted(&waiting, &_p) == STATUS_OK); }

    /* Pop head (Sara) into history */
    assert(list_move_head_to(&waiting, &history, STATE_CONSULTATION, &out) == STATUS_OK);
    assert(out.id == 2);
    assert(out.state == STATE_CONSULTATION);
    assert(list_count(&waiting) == 1);
    assert(list_count(&history) == 1);
    assert_order(&history, expected_history, 1, "take charge moves head to history");
    assert(history.head->patient.state == STATE_CONSULTATION);

    /* Finish consultation */
    assert(list_set_state(&history, 2, STATE_TRAITE) == STATUS_OK);
    assert(history.head->patient.state == STATE_TRAITE);
    (void)printf("[PASS] finish consultation sets TRAITE\n");

    /* empty waiting */
    list_clear(&waiting);
    assert(list_move_head_to(&waiting, &history, STATE_CONSULTATION, &out) == STATUS_EMPTY);
    (void)printf("[PASS] take charge on empty list\n");

    list_clear(&waiting);
    list_clear(&history);
}

static void test_auto_increment_id(void) {
    App app;
    Patient p;
    int id = 0;

    app_init(&app);
    assert(app.next_id == 1);

    /* Sequential auto IDs starting at 1 */
    id = app_next_id(&app);
    assert(id == 1);
    p = make_patient(id, "First", "08:00", 2, SERVICE_CARDIOLOGIE, ++app.seq);
    assert(list_insert_sorted(&app.waiting, &p) == STATUS_OK);
    app_record_id(&app, p.id);
    assert(app.next_id == 2);

    id = app_next_id(&app);
    assert(id == 2);
    p = make_patient(id, "Second", "08:05", 1, SERVICE_PEDIATRIE, ++app.seq);
    assert(list_insert_sorted(&app.waiting, &p) == STATUS_OK);
    app_record_id(&app, p.id);
    assert(app.next_id == 3);

    /* Manual higher ID advances next_id */
    p = make_patient(10, "Manual Ten", "08:10", 3, SERVICE_GENERALE, ++app.seq);
    assert(list_insert_sorted(&app.waiting, &p) == STATUS_OK);
    app_record_id(&app, p.id);
    assert(app_next_id(&app) == 11);

    /* Manual lower ID (gap fill) does not regress next_id */
    p = make_patient(5, "Manual Five", "08:15", 3, SERVICE_GENERALE, ++app.seq);
    assert(list_insert_sorted(&app.waiting, &p) == STATUS_OK);
    app_record_id(&app, p.id);
    assert(app_next_id(&app) == 11);

    /* Deleting a patient does not regress next_id */
    assert(list_delete(&app.waiting, 10) == STATUS_OK);
    assert(app_next_id(&app) == 11);

    /* IDs in history/aux1/aux2 are skipped if next_id collides */
    p = make_patient(11, "In History", "08:20", 1, SERVICE_NEUROLOGIE, ++app.seq);
    p.state = STATE_TRAITE;
    assert(list_append(&app.history, &p) == STATUS_OK);
    p = make_patient(12, "In Aux1", "08:25", 1, SERVICE_RADIOLOGIE, ++app.seq);
    assert(list_insert_sorted(&app.aux1, &p) == STATUS_OK);
    p = make_patient(13, "In Aux2", "08:30", 2, SERVICE_TRAUMATOLOGIE, ++app.seq);
    assert(list_insert_sorted(&app.aux2, &p) == STATUS_OK);
    assert(app_id_exists(&app, 11));
    assert(app_id_exists(&app, 12));
    assert(app_id_exists(&app, 13));
    assert(app_next_id(&app) == 14);

    /* Sync after load computes max across all lists */
    app.next_id = 1;
    app_sync_next_id(&app);
    assert(app.next_id == 14);
    assert(app_next_id(&app) == 14);

    /* INT_MAX manual ID does not overflow next_id */
    p = make_patient(INT_MAX, "Max ID", "08:35", 3, SERVICE_GENERALE, ++app.seq);
    assert(list_insert_sorted(&app.waiting, &p) == STATUS_OK);
    app_record_id(&app, p.id);
    assert(app.next_id == 14);
    app_sync_next_id(&app);
    assert(app.next_id == 14);

    /* Wrap-around when next_id is INT_MAX and INT_MAX is taken */
    app.next_id = INT_MAX;
    assert(app_next_id(&app) == 3);

    app_destroy(&app);
    (void)printf("[PASS] auto increment ID\n");
}

int main(void) {
    (void)printf("=== URGENCES+ tests ===\n\n");
    test_priority_fifo();
    test_duplicate_rejection();
    test_delete_head_middle_tail();
    test_change_urgency_reposition();
    test_split_stability();
    test_merge_duplicates_and_empty();
    test_kth_from_end();
    test_dedupe();
    test_save_load_round_trip();
    test_corrupted_load();
    test_take_charge_and_history();
    test_auto_increment_id();
    (void)printf("\nAll tests passed.\n");
    return 0;
}
