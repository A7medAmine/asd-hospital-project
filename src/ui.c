#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "advanced.h"
#include "stats.h"
#include "storage.h"

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#endif

#define DEFAULT_DATA_FILE "urgences.csv"
#define MAX_LINE 512
#define BAR_WIDTH 20

typedef struct {
    const char *app_title;
    const char *clock_label;
    const char *waiting_label;
    const char *menu_title;
    const char *bonus_title;
    const char *menu[16];
    const char *bonus_log;
    const char *bonus_undo;
    const char *bonus_demo;
    const char *bonus_visualize;
    const char *bonus_finish;
    const char *bonus_history;
    const char *bonus_lang;
    const char *bonus_color;
    const char *bonus_params;
    const char *prompt_choice;
    const char *invalid_choice;
    const char *press_enter;
    const char *cancelled;
    const char *confirm_yes;
    const char *confirm_no;
    const char *prompt_confirm;
    const char *prompt_id;
    const char *prompt_id_register;
    const char *prompt_name;
    const char *prompt_arrival;
    const char *prompt_urgency;
    const char *prompt_service;
    const char *prompt_new_urgency;
    const char *prompt_k;
    const char *prompt_path;
    const char *prompt_minutes;
    const char *confirm_quit;
    const char *offer_save;
    const char *confirm_replace;
    const char *confirm_overwrite;
    const char *confirm_demo;
    const char *saved_msg;
    const char *loaded_msg;
    const char *load_skipped;
    const char *file_open_error;
    const char *quit_bye;
    const char *eof_msg;
    const char *invalid_int;
    const char *invalid_time;
    const char *invalid_name;
    const char *invalid_range;
    const char *duplicate_id;
    const char *not_found;
    const char *empty_waiting;
    const char *no_consultation;
    const char *undo_empty;
    const char *undo_done;
    const char *undo_fail;
    const char *undo_cleared;
    const char *none;
    const char *ok;
    const char *err;
    const char *warn;
    const char *registered;
    const char *taken;
    const char *deleted;
    const char *urgency_changed;
    const char *finished;
    const char *split_done;
    const char *merge_done;
    const char *dedupe_done;
    const char *demo_title;
    const char *demo_expected;
    const char *demo_match;
    const char *demo_mismatch;
    const char *visualize_title;
    const char *history_title;
    const char *log_title;
    const char *stats_title;
    const char *search_title;
    const char *count_msg;
    const char *kth_msg;
    const char *kth_invalid;
    const char *minutes_updated;
    const char *minutes_title;
    const char *minutes_per_level;
    const char *lang_switched;
    const char *color_on;
    const char *color_off;
    const char *status_state;
    const char *estimated_wait;
    const char *minutes_unit;
    const char *end_label;
    const char *header_id;
    const char *header_name;
    const char *header_arrival;
    const char *header_urgency;
    const char *header_service;
    const char *header_state;
    const char *header_seq;
    const char *header_wait;
    const char *list1_title;
    const char *list2_title;
    const char *aux_not_empty;
    const char *waiting_not_empty;
    const char *merge_need_lists;
    const char *split_need_waiting;
    const char *search_not_found;
    const char *current_data_kept;
    const char *save_before_quit_fail;
    const char *quit_anyway;
    const char *total_taken;
    const char *total_waiting_stats;
    const char *treated_label;
    const char *in_consultation_label;
    const char *per_level;
    const char *per_service;
    const char *most_represented;
    const char *tie_note;
    const char *percent_label;
    const char *no_data_stats;
    const char *waiting_short;
    const char *history_short;
    const char *position_label;
    const char *services_menu;
    const char *load_partial;
    const char *input_eof_hint;
    const char *record_label;
    const char *yes_chars;
    const char *no_chars;
    const char *level_names[URGENCY_MAX + 1];
    const char *service_names[SERVICE_COUNT];
    const char *state_names[STATE_COUNT];
    const char *status_names[10];
    const char *load_issues[LOAD_ISSUE_COUNT];
    const char *log_events[EV_COUNT_EVENTS];
} UiStrings;

static const UiStrings STRINGS[LANG_COUNT] = {
    {
        .app_title = "URGENCES+ — Centre de commandement des urgences",
        .clock_label = "Horloge simulée",
        .waiting_label = "En attente",
        .menu_title = "Menu principal",
        .bonus_title = "Actions bonus",
        .menu = {
            "",
            "Enregistrer un patient",
            "Prendre en charge le patient suivant",
            "Supprimer un patient par ID",
            "Changer le niveau d'urgence",
            "Rechercher un patient par ID",
            "Afficher la file d'attente (ordre de traitement)",
            "Compter les patients en attente",
            "Scinder en liste1 (N1) et liste2 (N2-N3)",
            "Fusionner les deux listes de service",
            "k-ième patient depuis la fin",
            "Supprimer les doublons d'ID",
            "Statistiques",
            "Sauvegarder dans un fichier",
            "Charger depuis un fichier",
            "Quitter"
        },
        .bonus_log = "Journal d'audit",
        .bonus_undo = "Annuler la dernière action",
        .bonus_demo = "Mode démo",
        .bonus_visualize = "Visualiser la file",
        .bonus_finish = "Terminer une consultation",
        .bonus_history = "Historique",
        .bonus_lang = "Langue (FR/EN)",
        .bonus_color = "Couleurs",
        .bonus_params = "Paramétrer les durées",
        .prompt_choice = "Votre choix",
        .invalid_choice = "Choix invalide. Réessayez.",
        .press_enter = "Appuyez sur Entrée pour continuer...",
        .cancelled = "Action annulée.",
        .confirm_yes = "o",
        .confirm_no = "n",
        .prompt_confirm = "Confirmer ? (o/n) : ",
        .prompt_id = "ID du patient : ",
        .prompt_id_register = "ID du patient (vide = auto [%d]) : ",
        .prompt_name = "Nom complet : ",
        .prompt_arrival = "Heure d'arrivée (HH:MM, vide = maintenant) : ",
        .prompt_urgency = "Niveau d'urgence (1=critique, 2=urgent, 3=normal) : ",
        .prompt_service = "Service (1-6) : ",
        .prompt_new_urgency = "Nouveau niveau d'urgence (1-3) : ",
        .prompt_k = "k (1 = dernier) : ",
        .prompt_path = "Nom du fichier",
        .prompt_minutes = "Minutes pour le niveau %d (%s) [%d] : ",
        .confirm_quit = "Quitter URGENCES+ ?",
        .offer_save = "Sauvegarder avant de quitter ?",
        .confirm_replace = "Remplacer les données actuelles ?",
        .confirm_overwrite = "Le fichier existe. L'écraser ?",
        .confirm_demo = "Le mode démo remplace les données actuelles. Continuer ?",
        .saved_msg = "Données sauvegardées dans '%s'.",
        .loaded_msg = "Chargé : %zu en attente, %zu en historique, %zu auxiliaire(s), %zu ignoré(s).",
        .load_skipped = "Ligne %d ignorée : %s",
        .file_open_error = "Impossible d'ouvrir '%s'.",
        .quit_bye = "Merci d'avoir utilisé URGENCES+. À bientôt.",
        .eof_msg = "Fin de l'entrée. Au revoir.",
        .invalid_int = "Entier invalide.",
        .invalid_time = "Heure invalide (format HH:MM, 00:00-23:59).",
        .invalid_name = "Nom invalide (1-63 caractères, sans ';').",
        .invalid_range = "Valeur hors plage.",
        .duplicate_id = "ID déjà présent (file d'attente ou historique).",
        .not_found = "Patient introuvable.",
        .empty_waiting = "La file d'attente est vide.",
        .no_consultation = "Aucune consultation en cours.",
        .undo_empty = "Aucune action à annuler.",
        .undo_done = "Dernière action annulée.",
        .undo_fail = "Annulation impossible pour cette action.",
        .undo_cleared = "Historique d'annulation réinitialisé.",
        .none = "—",
        .ok = "OK",
        .err = "Erreur",
        .warn = "Attention",
        .registered = "Patient enregistré.",
        .taken = "Patient pris en charge (état = CONSULTATION).",
        .deleted = "Patient supprimé.",
        .urgency_changed = "Urgence modifiée (repositionnement par seq d'origine).",
        .finished = "Consultation terminée (état = TRAITE).",
        .split_done = "File scindée : N1 dans liste1, N2-N3 dans liste2 (cellules réutilisées).",
        .merge_done = "Listes fusionnées dans la file d'attente (ordre priorité + seq).",
        .dedupe_done = "Doublons supprimés : %zu.",
        .demo_title = "Mode démo — échantillon du sujet",
        .demo_expected = "Ordre attendu : Sara Mansouri, Lina Haddad, Amine Cherif, Ali Benali, Yacine Bouzid",
        .demo_match = "Résultat : conforme.",
        .demo_mismatch = "Résultat : non conforme.",
        .visualize_title = "Visualisation de la file (chaîne de cellules)",
        .history_title = "Historique des patients pris en charge",
        .log_title = "Journal d'audit",
        .stats_title = "Statistiques",
        .search_title = "Recherche de patient",
        .count_msg = "Patients en attente : %zu",
        .kth_msg = "Le %zu-ième patient depuis la fin est :",
        .kth_invalid = "k invalide (liste vide ou k hors plage).",
        .minutes_updated = "Durées mises à jour.",
        .minutes_title = "Paramétrage des durées estimées (minutes par niveau)",
        .minutes_per_level = "N%d (%s) : %d min",
        .lang_switched = "Langue : Français.",
        .color_on = "Couleurs activées.",
        .color_off = "Couleurs désactivées.",
        .status_state = "État",
        .estimated_wait = "Attente estimée",
        .minutes_unit = "min",
        .end_label = "NULL",
        .header_id = "ID",
        .header_name = "Nom",
        .header_arrival = "Arrivée",
        .header_urgency = "Niv.",
        .header_service = "Service",
        .header_state = "État",
        .header_seq = "Seq",
        .header_wait = "Attente",
        .list1_title = "Liste 1 — Niveau 1 (critique)",
        .list2_title = "Liste 2 — Niveaux 2-3 (urgent/normal)",
        .aux_not_empty = "Les listes auxiliaires doivent être vides (fusionnez d'abord).",
        .waiting_not_empty = "La file d'attente doit être vide pour fusionner (option 8 d'abord).",
        .merge_need_lists = "Les deux listes de service sont vides. Faites d'abord la scission (option 8).",
        .split_need_waiting = "La file d'attente est vide : rien à scinder.",
        .search_not_found = "Aucun patient avec l'ID %d.",
        .current_data_kept = "Données actuelles conservées.",
        .save_before_quit_fail = "Sauvegarde échouée.",
        .quit_anyway = "Quitter quand même ?",
        .total_taken = "Patients pris en charge",
        .total_waiting_stats = "Total en attente",
        .treated_label = "Traités",
        .in_consultation_label = "En consultation",
        .per_level = "Par niveau d'urgence",
        .per_service = "Par service médical",
        .most_represented = "Niveau le plus représenté",
        .tie_note = "(égalité : tous les niveaux max affichés)",
        .percent_label = "pourcentage",
        .no_data_stats = "Aucune donnée pour les statistiques.",
        .waiting_short = "attente",
        .history_short = "historique",
        .position_label = "Position",
        .services_menu = "Services :",
        .load_partial = "Chargement terminé avec avertissements.",
        .input_eof_hint = "Entrée interrompue.",
        .record_label = "Dossier patient",
        .yes_chars = "oy",
        .no_chars = "n",
        .level_names = {"", "Critique", "Urgent", "Normal"},
        .service_names = {"Cardiologie", "Pédiatrie", "Traumatologie", "Neurologie", "Radiologie", "Médecine générale"},
        .state_names = {"En attente", "En consultation", "Traité"},
        .status_names = {"OK", "Liste vide", "Introuvable", "Doublon", "Mémoire insuffisante", "Invalide", "Erreur E/S", "Corrompu", "Annulé", "Erreur"},
        .load_issues = {
            "nombre de champs incorrect",
            "ID invalide",
            "nom invalide",
            "heure invalide",
            "urgence invalide (1-3)",
            "service inconnu",
            "état inconnu",
            "séquence invalide",
            "liste inconnue",
            "ID en double",
            "état incompatible avec la liste",
            "ligne trop longue",
            "mémoire insuffisante"
        },
        .log_events = {
            "Enregistrement", "Prise en charge", "Suppression", "Changement urgence",
            "Fin consultation", "Scission", "Fusion", "Dédoublonnage",
            "Sauvegarde", "Chargement", "Annulation", "Démo",
            "Configuration", "Langue", "Couleurs", "Recherche",
            "Affichage", "Comptage", "Statistiques", "k-ième",
            "Visualisation", "Historique"
        }
    },
    {
        .app_title = "URGENCES+ — Hospital Emergency Command Center",
        .clock_label = "Simulated clock",
        .waiting_label = "Waiting",
        .menu_title = "Main menu",
        .bonus_title = "Bonus actions",
        .menu = {
            "",
            "Register a patient",
            "Take charge of next patient",
            "Delete patient by ID",
            "Change urgency level",
            "Search patient by ID",
            "Display waiting list (treatment order)",
            "Count waiting patients",
            "Split into list1 (L1) and list2 (L2-L3)",
            "Merge two service lists",
            "k-th patient from the end",
            "Remove duplicate IDs",
            "Statistics",
            "Save to file",
            "Load from file",
            "Quit"
        },
        .bonus_log = "Audit log",
        .bonus_undo = "Undo last action",
        .bonus_demo = "Demo mode",
        .bonus_visualize = "Visualize list",
        .bonus_finish = "Finish consultation",
        .bonus_history = "History",
        .bonus_lang = "Language (FR/EN)",
        .bonus_color = "Colors",
        .bonus_params = "Set wait durations",
        .prompt_choice = "Your choice",
        .invalid_choice = "Invalid choice. Try again.",
        .press_enter = "Press Enter to continue...",
        .cancelled = "Action cancelled.",
        .confirm_yes = "y",
        .confirm_no = "n",
        .prompt_confirm = "Confirm? (y/n): ",
        .prompt_id = "Patient ID: ",
        .prompt_id_register = "Patient ID (empty = auto [%d]): ",
        .prompt_name = "Full name: ",
        .prompt_arrival = "Arrival time (HH:MM, empty = now): ",
        .prompt_urgency = "Urgency level (1=critical, 2=urgent, 3=normal): ",
        .prompt_service = "Service (1-6): ",
        .prompt_new_urgency = "New urgency level (1-3): ",
        .prompt_k = "k (1 = last): ",
        .prompt_path = "File name",
        .prompt_minutes = "Minutes for level %d (%s) [%d]: ",
        .confirm_quit = "Quit URGENCES+?",
        .offer_save = "Save before quitting?",
        .confirm_replace = "Replace current data?",
        .confirm_overwrite = "File exists. Overwrite?",
        .confirm_demo = "Demo mode replaces current data. Continue?",
        .saved_msg = "Data saved to '%s'.",
        .loaded_msg = "Loaded: %zu waiting, %zu history, %zu auxiliary, %zu skipped.",
        .load_skipped = "Line %d skipped: %s",
        .file_open_error = "Cannot open '%s'.",
        .quit_bye = "Thank you for using URGENCES+. Goodbye.",
        .eof_msg = "End of input. Goodbye.",
        .invalid_int = "Invalid integer.",
        .invalid_time = "Invalid time (format HH:MM, 00:00-23:59).",
        .invalid_name = "Invalid name (1-63 chars, no ';').",
        .invalid_range = "Value out of range.",
        .duplicate_id = "ID already exists (waiting or history).",
        .not_found = "Patient not found.",
        .empty_waiting = "Waiting list is empty.",
        .no_consultation = "No consultation in progress.",
        .undo_empty = "Nothing to undo.",
        .undo_done = "Last action undone.",
        .undo_fail = "Cannot undo this action.",
        .undo_cleared = "Undo history cleared.",
        .none = "—",
        .ok = "OK",
        .err = "Error",
        .warn = "Warning",
        .registered = "Patient registered.",
        .taken = "Patient taken in charge (state = CONSULTATION).",
        .deleted = "Patient deleted.",
        .urgency_changed = "Urgency changed (repositioned by original seq).",
        .finished = "Consultation finished (state = TRAITE).",
        .split_done = "List split: L1 in list1, L2-L3 in list2 (cells reused).",
        .merge_done = "Lists merged into waiting list (priority + seq order).",
        .dedupe_done = "Duplicates removed: %zu.",
        .demo_title = "Demo mode — assignment sample",
        .demo_expected = "Expected order: Sara Mansouri, Lina Haddad, Amine Cherif, Ali Benali, Yacine Bouzid",
        .demo_match = "Result: match.",
        .demo_mismatch = "Result: mismatch.",
        .visualize_title = "List visualization (cell chain)",
        .history_title = "History of taken-in-charge patients",
        .log_title = "Audit log",
        .stats_title = "Statistics",
        .search_title = "Patient search",
        .count_msg = "Waiting patients: %zu",
        .kth_msg = "The %zu-th patient from the end is:",
        .kth_invalid = "Invalid k (empty list or k out of range).",
        .minutes_updated = "Durations updated.",
        .minutes_title = "Estimated wait configuration (minutes per level)",
        .minutes_per_level = "L%d (%s): %d min",
        .lang_switched = "Language: English.",
        .color_on = "Colors enabled.",
        .color_off = "Colors disabled.",
        .status_state = "State",
        .estimated_wait = "Estimated wait",
        .minutes_unit = "min",
        .end_label = "NULL",
        .header_id = "ID",
        .header_name = "Name",
        .header_arrival = "Arrival",
        .header_urgency = "Lvl",
        .header_service = "Service",
        .header_state = "State",
        .header_seq = "Seq",
        .header_wait = "Wait",
        .list1_title = "List 1 — Level 1 (critical)",
        .list2_title = "List 2 — Levels 2-3 (urgent/normal)",
        .aux_not_empty = "Auxiliary lists must be empty (merge first).",
        .waiting_not_empty = "Waiting list must be empty to merge (use option 8 first).",
        .merge_need_lists = "Both service lists are empty. Split first (option 8).",
        .split_need_waiting = "Waiting list is empty: nothing to split.",
        .search_not_found = "No patient with ID %d.",
        .current_data_kept = "Current data kept.",
        .save_before_quit_fail = "Save failed.",
        .quit_anyway = "Quit anyway?",
        .total_taken = "Patients taken in charge",
        .total_waiting_stats = "Total waiting",
        .treated_label = "Treated",
        .in_consultation_label = "In consultation",
        .per_level = "By urgency level",
        .per_service = "By medical service",
        .most_represented = "Most represented level",
        .tie_note = "(tie: all max levels shown)",
        .percent_label = "percentage",
        .no_data_stats = "No data for statistics.",
        .waiting_short = "waiting",
        .history_short = "history",
        .position_label = "Position",
        .services_menu = "Services:",
        .load_partial = "Load completed with warnings.",
        .input_eof_hint = "Input interrupted.",
        .record_label = "Patient record",
        .yes_chars = "y",
        .no_chars = "n",
        .level_names = {"", "Critical", "Urgent", "Normal"},
        .service_names = {"Cardiology", "Pediatrics", "Traumatology", "Neurology", "Radiology", "General medicine"},
        .state_names = {"Waiting", "In consultation", "Treated"},
        .status_names = {"OK", "Empty list", "Not found", "Duplicate", "Out of memory", "Invalid", "I/O error", "Corrupt", "Aborted", "Error"},
        .load_issues = {
            "wrong field count",
            "invalid ID",
            "invalid name",
            "invalid time",
            "invalid urgency (1-3)",
            "unknown service",
            "unknown state",
            "invalid sequence",
            "unknown list",
            "duplicate ID",
            "state/list mismatch",
            "line too long",
            "out of memory"
        },
        .log_events = {
            "Register", "Take charge", "Delete", "Change urgency",
            "Finish consultation", "Split", "Merge", "Deduplicate",
            "Save", "Load", "Undo", "Demo",
            "Config", "Language", "Colors", "Search",
            "Display", "Count", "Statistics", "k-th",
            "Visualize", "History"
        }
    }
};

static const UiStrings *S(const App *app) {
    return &STRINGS[(app != NULL && app->lang == LANG_EN) ? LANG_EN : LANG_FR];
}

static const char *C(const App *app, const char *code) {
    if (app == NULL || !app->color) {
        return "";
    }
    return code;
}

static const char *level_color(const App *app, int urgency) {
    if (urgency == 1) {
        return C(app, "\x1b[31m");
    }
    if (urgency == 2) {
        return C(app, "\x1b[33m");
    }
    return C(app, "\x1b[32m");
}

static void print_rule(const App *app, char ch, int width) {
    int i = 0;
    (void)app;
    for (i = 0; i < width; i++) {
        (void)putchar(ch);
    }
    (void)putchar('\n');
}

static void ui_pause(App *app) {
    char buf[8];
    if (app == NULL || app->input_eof) {
        return;
    }
    (void)printf("\n%s", S(app)->press_enter);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
        app->input_eof = true;
        (void)printf("\n");
        return;
    }
    while (strchr(buf, '\n') == NULL) {
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            app->input_eof = true;
            return;
        }
    }
}

static void trim(char *text) {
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

static bool read_line(App *app, const char *prompt, char *buf, size_t size) {
    size_t len = 0;
    if (app == NULL || buf == NULL || size == 0) {
        return false;
    }
    buf[0] = '\0';
    if (app->input_eof) {
        return false;
    }
    if (prompt != NULL) {
        (void)printf("%s", prompt);
        (void)fflush(stdout);
    }
    if (fgets(buf, size, stdin) == NULL) {
        app->input_eof = true;
        buf[0] = '\0';
        (void)printf("\n");
        return false;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        if (len > 1 && buf[len - 2] == '\r') {
            buf[len - 2] = '\0';
        }
    } else if (!feof(stdin)) {
        int ch = 0;
        /* Drain remainder of an overlong line to keep buffer clean. */
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard */
        }
        if (ch == EOF) {
            app->input_eof = true;
        }
    }
    trim(buf);
    return true;
}

static bool parse_int_strict(const char *text, int *out) {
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
    if (value < INT_MIN || value > INT_MAX) {
        return false;
    }
    *out = (int)value;
    return true;
}

static bool read_int(App *app, const char *prompt, int min, int max, int *out) {
    char line[MAX_LINE];
    int value = 0;
    for (;;) {
        if (!read_line(app, prompt, line, sizeof(line))) {
            return false;
        }
        if (line[0] == '\0') {
            (void)printf("%s%s%s\n", C(app, "\x1b[31m"), S(app)->invalid_int, C(app, "\x1b[0m"));
            continue;
        }
        if (!parse_int_strict(line, &value) || value < min || value > max) {
            (void)printf("%s%s (%d-%d)%s\n", C(app, "\x1b[31m"), S(app)->invalid_range, min, max, C(app, "\x1b[0m"));
            continue;
        }
        *out = value;
        return true;
    }
}

static bool read_optional_int(App *app, const char *prompt, int min, int max, int default_value, int *out) {
    char line[MAX_LINE];
    int value = 0;
    for (;;) {
        if (!read_line(app, prompt, line, sizeof(line))) {
            return false;
        }
        if (line[0] == '\0') {
            *out = default_value;
            return true;
        }
        if (!parse_int_strict(line, &value)) {
            (void)printf("%s%s%s\n", C(app, "\x1b[31m"), S(app)->invalid_int, C(app, "\x1b[0m"));
            continue;
        }
        if (value < min || value > max) {
            (void)printf("%s%s (%d-%d)%s\n", C(app, "\x1b[31m"), S(app)->invalid_range, min, max, C(app, "\x1b[0m"));
            continue;
        }
        *out = value;
        return true;
    }
}

static bool confirm(App *app, const char *question) {
    char line[MAX_LINE];
    for (;;) {
        char prompt[MAX_LINE];
        (void)snprintf(prompt, sizeof(prompt), "%s (%s/%s) : ", question, S(app)->confirm_yes, S(app)->confirm_no);
        if (!read_line(app, prompt, line, sizeof(line))) {
            return false;
        }
        if (line[0] == '\0') {
            continue;
        }
        if (line[0] == 'o' || line[0] == 'O' || line[0] == 'y' || line[0] == 'Y') {
            return true;
        }
        if (line[0] == 'n' || line[0] == 'N') {
            return false;
        }
        (void)printf("%s%s%s\n", C(app, "\x1b[33m"), S(app)->invalid_choice, C(app, "\x1b[0m"));
    }
}

static int now_minutes(void) {
    time_t t = time(NULL);
    struct tm *tmv = localtime(&t);
    if (tmv == NULL) {
        return 0;
    }
    return tmv->tm_hour * 60 + tmv->tm_min;
}

static void format_clock(char out[16]) {
    time_t t = time(NULL);
    struct tm *tmv = localtime(&t);
    if (tmv == NULL) {
        (void)snprintf(out, 16, "--:--:--");
        return;
    }
    (void)snprintf(out, 16, "%02d:%02d:%02d", tmv->tm_hour, tmv->tm_min, tmv->tm_sec);
}

static void print_mini_bar(const App *app) {
    int level = 0;
    for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
        size_t count = 0;
        size_t blocks = 0;
        size_t i = 0;
        const Node *cur = app->waiting.head;
        while (cur != NULL) {
            if (cur->patient.urgency == level) {
                count++;
            }
            cur = cur->next;
        }
        blocks = count;
        if (blocks > 8) {
            blocks = 8;
        }
        (void)printf(" %sN%d%s ", level_color(app, level), level, C(app, "\x1b[0m"));
        if (count == 0) {
            (void)printf("%s·%s", C(app, "\x1b[2m"), C(app, "\x1b[0m"));
        } else {
            (void)printf("%s", level_color(app, level));
            for (i = 0; i < blocks; i++) {
                (void)printf("█");
            }
            (void)printf("%s", C(app, "\x1b[0m"));
        }
        (void)printf(" %zu", count);
    }
}

static void dashboard(const App *app) {
    char clockbuf[16];
    const UiStrings *s = S(app);
    format_clock(clockbuf);
    (void)printf("\n%s╔══════════════════════════════════════════════════════════════════════════════╗%s\n",
                 C(app, "\x1b[36m"), C(app, "\x1b[0m"));
    (void)printf("%s║%s %-76s %s║%s\n", C(app, "\x1b[36m"), C(app, "\x1b[0m"), s->app_title, C(app, "\x1b[36m"), C(app, "\x1b[0m"));
    (void)printf("%s╚══════════════════════════════════════════════════════════════════════════════╝%s\n",
                 C(app, "\x1b[36m"), C(app, "\x1b[0m"));
    (void)printf("%s%s:%s %s  |  %s:%s %s%zu%s  |",
                 C(app, "\x1b[1m"), s->clock_label, C(app, "\x1b[0m"), clockbuf,
                 s->waiting_label, C(app, "\x1b[0m"), C(app, "\x1b[1m"), list_count(&app->waiting), C(app, "\x1b[0m"));
    print_mini_bar(app);
    (void)printf("\n");
    print_rule(app, '-', 80);
}

static void print_status(App *app, Status st) {
    const UiStrings *s = S(app);
    const char *msg = s->status_names[9];
    if (st >= 0 && st <= STATUS_ABORTED) {
        msg = s->status_names[st];
    }
    if (st == STATUS_OK) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), s->ok, C(app, "\x1b[0m"), msg);
    } else {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[31m"), s->err, C(app, "\x1b[0m"), msg);
    }
}

static void print_patient_record(const App *app, const Patient *p, int est_wait_minutes) {
    char arr[PATIENT_ARRIVAL_STR_MAX];
    const UiStrings *s = S(app);
    if (p == NULL) {
        return;
    }
    patient_format_arrival(p->arrival_minutes, arr);
    (void)printf("%s%s%s\n", C(app, "\x1b[1m"), s->record_label, C(app, "\x1b[0m"));
    (void)printf("  %s: %d\n", s->header_id, p->id);
    (void)printf("  %s: %s\n", s->header_name, p->name);
    (void)printf("  %s: %s\n", s->header_arrival, arr);
    (void)printf("  %s: %sN%d%s - %s\n", s->header_urgency, level_color(app, p->urgency), p->urgency, C(app, "\x1b[0m"), s->level_names[p->urgency]);
    (void)printf("  %s: %s\n", s->header_service, s->service_names[p->service]);
    (void)printf("  %s: %s\n", s->header_state, s->state_names[p->state]);
    (void)printf("  %s: %lu\n", s->header_seq, p->seq);
    if (est_wait_minutes >= 0) {
        (void)printf("  %s: %d %s\n", s->estimated_wait, est_wait_minutes, s->minutes_unit);
    }
}

static void print_list_table(const App *app, const List *list, const char *title, int start_wait_minutes) {
    const UiStrings *s = S(app);
    const Node *cur = NULL;
    size_t index = 0;
    int accumulated = start_wait_minutes;

    (void)printf("\n%s%s%s\n", C(app, "\x1b[1m"), title, C(app, "\x1b[0m"));
    if (list == NULL || list->head == NULL) {
        (void)printf("  (%s)\n", s->empty_waiting);
        return;
    }

    (void)printf("%s%-4s %-4s %-24s %-7s %-4s %-16s %-16s %-8s%s\n",
                 C(app, "\x1b[2m"),
                 "#", s->header_id, s->header_name, s->header_arrival,
                 s->header_urgency, s->header_service, s->header_state, s->header_wait,
                 C(app, "\x1b[0m"));
    (void)printf("------------------------------------------------------------------------------------------\n");

    cur = list->head;
    while (cur != NULL) {
        char arr[PATIENT_ARRIVAL_STR_MAX];
        int est = accumulated;
        char wait_buf[32];
        index++;
        patient_format_arrival(cur->patient.arrival_minutes, arr);
        if (est < 0) {
            (void)snprintf(wait_buf, sizeof(wait_buf), "%s", s->none);
        } else {
            (void)snprintf(wait_buf, sizeof(wait_buf), "%d %s", est, s->minutes_unit);
        }
        (void)printf("%-4zu %-4d %-24.24s %-7s %sN%d%s %-16.16s %-16.16s %-8s\n",
                     index,
                     cur->patient.id,
                     cur->patient.name,
                     arr,
                     level_color(app, cur->patient.urgency),
                     cur->patient.urgency,
                     C(app, "\x1b[0m"),
                     s->service_names[cur->patient.service],
                     s->state_names[cur->patient.state],
                     wait_buf);
        if (cur->patient.urgency >= URGENCY_MIN && cur->patient.urgency <= URGENCY_MAX) {
            accumulated += app->minutes[cur->patient.urgency];
        }
        cur = cur->next;
    }
}

static int estimate_wait_for_id(const App *app, const List *list, int id, int start_wait_minutes) {
    const Node *cur = NULL;
    int accumulated = start_wait_minutes;
    if (app == NULL || list == NULL) {
        return -1;
    }
    cur = list->head;
    while (cur != NULL) {
        if (cur->patient.id == id) {
            return accumulated;
        }
        if (cur->patient.urgency >= URGENCY_MIN && cur->patient.urgency <= URGENCY_MAX) {
            accumulated += app->minutes[cur->patient.urgency];
        }
        cur = cur->next;
    }
    return -1;
}

static void push_undo_action(App *app, UndoType type, int id, int old_urgency, UndoLocation loc, const Patient *snapshot) {
    UndoRecord rec;
    Status st;
    if (app == NULL) {
        return;
    }
    memset(&rec, 0, sizeof(rec));
    rec.type = type;
    rec.patient_id = id;
    rec.old_urgency = old_urgency;
    rec.location = loc;
    if (snapshot != NULL) {
        rec.snapshot = *snapshot;
    }
    st = undo_push(&app->undo, &rec);
    if (st != STATUS_OK) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->status_names[STATUS_NO_MEMORY]);
    }
}

static void log_event(App *app, LogEvent ev, int patient_id, int detail) {
    if (app == NULL) {
        return;
    }
    (void)log_add(&app->log, ev, patient_id, detail);
}

static List *find_list_by_id(App *app, int id, UndoLocation *loc_out) {
    if (app == NULL) {
        return NULL;
    }
    if (list_contains_id(&app->waiting, id)) {
        if (loc_out != NULL) *loc_out = UNDO_LOC_WAITING;
        return &app->waiting;
    }
    if (list_contains_id(&app->aux1, id)) {
        if (loc_out != NULL) *loc_out = UNDO_LOC_AUX1;
        return &app->aux1;
    }
    if (list_contains_id(&app->aux2, id)) {
        if (loc_out != NULL) *loc_out = UNDO_LOC_AUX2;
        return &app->aux2;
    }
    if (list_contains_id(&app->history, id)) {
        if (loc_out != NULL) *loc_out = UNDO_LOC_HISTORY;
        return &app->history;
    }
    return NULL;
}

static void op_register(App *app) {
    Patient p;
    int id = 0;
    int auto_id = 0;
    char id_prompt[MAX_LINE];
    char name[MAX_LINE];
    char arr_line[MAX_LINE];
    int arrival = 0;
    int urgency = 0;
    int service_choice = 0;
    int i = 0;
    Status st;

    dashboard(app);
    (void)printf("%s[1] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[1], C(app, "\x1b[0m"));

    auto_id = app_next_id(app);
    if (auto_id <= 0) {
        print_status(app, STATUS_INVALID);
        return;
    }
    (void)snprintf(id_prompt, sizeof(id_prompt), S(app)->prompt_id_register, auto_id);
    if (!read_optional_int(app, id_prompt, 1, INT_MAX, auto_id, &id)) {
        return;
    }
    if (app_id_exists(app, id)) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"), S(app)->duplicate_id);
        return;
    }

    for (;;) {
        if (!read_line(app, S(app)->prompt_name, name, sizeof(name))) {
            return;
        }
        if (patient_name_valid(name)) {
            break;
        }
        (void)printf("%s%s%s\n", C(app, "\x1b[31m"), S(app)->invalid_name, C(app, "\x1b[0m"));
    }

    for (;;) {
        if (!read_line(app, S(app)->prompt_arrival, arr_line, sizeof(arr_line))) {
            return;
        }
        if (arr_line[0] == '\0') {
            arrival = now_minutes();
            break;
        }
        if (patient_parse_arrival(arr_line, &arrival)) {
            break;
        }
        (void)printf("%s%s%s\n", C(app, "\x1b[31m"), S(app)->invalid_time, C(app, "\x1b[0m"));
    }

    if (!read_int(app, S(app)->prompt_urgency, URGENCY_MIN, URGENCY_MAX, &urgency)) {
        return;
    }

    (void)printf("%s\n", S(app)->services_menu);
    for (i = 0; i < SERVICE_COUNT; i++) {
        (void)printf("  %d. %s\n", i + 1, S(app)->service_names[i]);
    }
    if (!read_int(app, S(app)->prompt_service, 1, SERVICE_COUNT, &service_choice)) {
        return;
    }

    memset(&p, 0, sizeof(p));
    p.id = id;
    (void)snprintf(p.name, sizeof(p.name), "%.63s", name);
    p.arrival_minutes = arrival;
    p.urgency = urgency;
    p.service = (Service)(service_choice - 1);
    p.state = STATE_ATTENTE;
    p.seq = app->seq + 1;

    st = list_insert_sorted(&app->waiting, &p);
    if (st != STATUS_OK) {
        print_status(app, st);
        return;
    }
    app->seq++;
    app_record_id(app, p.id);
    push_undo_action(app, UNDO_REGISTER, p.id, 0, UNDO_LOC_WAITING, &p);
    log_event(app, EV_REGISTER, p.id, urgency);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->registered);
    print_patient_record(app, &p, estimate_wait_for_id(app, &app->waiting, p.id, 0));
}

static void op_take_charge(App *app) {
    Patient out;
    Status st;
    dashboard(app);
    (void)printf("%s[2] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[2], C(app, "\x1b[0m"));
    st = list_move_head_to(&app->waiting, &app->history, STATE_CONSULTATION, &out);
    if (st != STATUS_OK) {
        if (st == STATUS_EMPTY) {
            (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->empty_waiting);
        } else {
            print_status(app, st);
        }
        return;
    }
    push_undo_action(app, UNDO_TAKE, out.id, 0, UNDO_LOC_HISTORY, &out);
    log_event(app, EV_TAKE, out.id, 0);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->taken);
    print_patient_record(app, &out, -1);
}

static void op_delete(App *app) {
    int id = 0;
    List *list = NULL;
    UndoLocation loc = UNDO_LOC_WAITING;
    Patient removed;
    Status st;

    dashboard(app);
    (void)printf("%s[3] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[3], C(app, "\x1b[0m"));
    if (!read_int(app, S(app)->prompt_id, 1, INT_MAX, &id)) {
        return;
    }
    list = find_list_by_id(app, id, &loc);
    if (list == NULL) {
        (void)printf("%s[%s]%s ", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"));
        (void)printf(S(app)->search_not_found, id);
        (void)printf("\n");
        return;
    }
    st = list_delete_get(list, id, &removed);
    if (st != STATUS_OK) {
        print_status(app, st);
        return;
    }
    push_undo_action(app, UNDO_DELETE, removed.id, removed.urgency, loc, &removed);
    log_event(app, EV_DELETE, removed.id, 0);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->deleted);
    print_patient_record(app, &removed, -1);
}

static void op_change_urgency(App *app) {
    int id = 0;
    int new_urgency = 0;
    int old_urgency = 0;
    const Node *node = NULL;
    Status st;

    dashboard(app);
    (void)printf("%s[4] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[4], C(app, "\x1b[0m"));
    if (!read_int(app, S(app)->prompt_id, 1, INT_MAX, &id)) {
        return;
    }
    if (!list_contains_id(&app->waiting, id)) {
        if (list_contains_id(&app->history, id) || list_contains_id(&app->aux1, id) || list_contains_id(&app->aux2, id)) {
            (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->not_found);
            if (app->lang == LANG_FR) {
                (void)printf("%s%s%s\n", C(app, "\x1b[2m"), "(Le patient n'est pas dans la file d'attente principale.)", C(app, "\x1b[0m"));
            } else {
                (void)printf("%s%s%s\n", C(app, "\x1b[2m"), "(Patient is not in the main waiting list.)", C(app, "\x1b[0m"));
            }
        } else {
            (void)printf("%s[%s]%s ", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"));
            (void)printf(S(app)->search_not_found, id);
            (void)printf("\n");
        }
        return;
    }
    if (!read_int(app, S(app)->prompt_new_urgency, URGENCY_MIN, URGENCY_MAX, &new_urgency)) {
        return;
    }
    st = list_change_urgency(&app->waiting, id, new_urgency, &old_urgency);
    if (st != STATUS_OK) {
        print_status(app, st);
        return;
    }
    push_undo_action(app, UNDO_URGENCY, id, old_urgency, UNDO_LOC_WAITING, NULL);
    log_event(app, EV_URGENCY, id, new_urgency);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->urgency_changed);
    node = list_find_node(&app->waiting, id);
    if (node != NULL) {
        print_patient_record(app, &node->patient, estimate_wait_for_id(app, &app->waiting, id, 0));
    }
}

static void op_search(App *app) {
    int id = 0;
    const Node *node = NULL;
    dashboard(app);
    (void)printf("%s[5] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[5], C(app, "\x1b[0m"));
    if (!read_int(app, S(app)->prompt_id, 1, INT_MAX, &id)) {
        return;
    }
    node = list_find_node(&app->waiting, id);
    if (node != NULL) {
        log_event(app, EV_SEARCH, id, 0);
        print_patient_record(app, &node->patient, estimate_wait_for_id(app, &app->waiting, id, 0));
        return;
    }
    node = list_find_node(&app->aux1, id);
    if (node != NULL) {
        log_event(app, EV_SEARCH, id, 0);
        print_patient_record(app, &node->patient, estimate_wait_for_id(app, &app->aux1, id, 0));
        (void)printf("  (%s: %s)\n", S(app)->position_label, S(app)->list1_title);
        return;
    }
    node = list_find_node(&app->aux2, id);
    if (node != NULL) {
        int start = 0;
        const Node *c = app->aux1.head;
        while (c != NULL) {
            if (c->patient.urgency >= URGENCY_MIN && c->patient.urgency <= URGENCY_MAX) {
                start += app->minutes[c->patient.urgency];
            }
            c = c->next;
        }
        log_event(app, EV_SEARCH, id, 0);
        print_patient_record(app, &node->patient, estimate_wait_for_id(app, &app->aux2, id, start));
        (void)printf("  (%s: %s)\n", S(app)->position_label, S(app)->list2_title);
        return;
    }
    node = list_find_node(&app->history, id);
    if (node != NULL) {
        log_event(app, EV_SEARCH, id, 0);
        print_patient_record(app, &node->patient, -1);
        (void)printf("  (%s: %s)\n", S(app)->position_label, S(app)->history_title);
        return;
    }
    (void)printf("%s[%s]%s ", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"));
    (void)printf(S(app)->search_not_found, id);
    (void)printf("\n");
}

static void op_display(App *app) {
    dashboard(app);
    (void)printf("%s[6] %s%s\n", C(app, "\x1b[1m"), S(app)->menu[6], C(app, "\x1b[0m"));
    log_event(app, EV_DISPLAY, 0, (int)list_count(&app->waiting));
    print_list_table(app, &app->waiting, S(app)->menu[6], 0);
    if (app->aux1.head != NULL || app->aux2.head != NULL) {
        int start2 = 0;
        const Node *c = app->aux1.head;
        while (c != NULL) {
            start2 += app->minutes[c->patient.urgency];
            c = c->next;
        }
        print_list_table(app, &app->aux1, S(app)->list1_title, 0);
        print_list_table(app, &app->aux2, S(app)->list2_title, start2);
    }
}

static void op_count(App *app) {
    dashboard(app);
    (void)printf("%s[7] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[7], C(app, "\x1b[0m"));
    (void)printf(S(app)->count_msg, list_count(&app->waiting));
    (void)printf("\n");
    if (app->aux1.count > 0 || app->aux2.count > 0) {
        (void)printf("  %s: %zu | %s: %zu\n", S(app)->list1_title, app->aux1.count, S(app)->list2_title, app->aux2.count);
    }
    log_event(app, EV_COUNT, 0, (int)list_count(&app->waiting));
}

static void op_split(App *app) {
    Status st;
    dashboard(app);
    (void)printf("%s[8] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[8], C(app, "\x1b[0m"));
    if (app->aux1.head != NULL || app->aux2.head != NULL) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->aux_not_empty);
        return;
    }
    if (app->waiting.head == NULL) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->split_need_waiting);
        return;
    }
    st = list_split_levels(&app->waiting, &app->aux1, &app->aux2);
    if (st != STATUS_OK) {
        print_status(app, st);
        return;
    }
    push_undo_action(app, UNDO_SPLIT, 0, 0, UNDO_LOC_WAITING, NULL);
    log_event(app, EV_SPLIT, 0, (int)(app->aux1.count + app->aux2.count));
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->split_done);
    {
        int start2 = 0;
        const Node *c = app->aux1.head;
        while (c != NULL) {
            if (c->patient.urgency >= URGENCY_MIN && c->patient.urgency <= URGENCY_MAX) {
                start2 += app->minutes[c->patient.urgency];
            }
            c = c->next;
        }
        print_list_table(app, &app->aux1, S(app)->list1_title, 0);
        print_list_table(app, &app->aux2, S(app)->list2_title, start2);
    }
}

static void op_merge(App *app) {
    Status st;
    dashboard(app);
    (void)printf("%s[9] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[9], C(app, "\x1b[0m"));
    if (app->aux1.head == NULL && app->aux2.head == NULL) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->merge_need_lists);
        return;
    }
    if (app->waiting.head != NULL) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->waiting_not_empty);
        return;
    }
    st = list_merge_sorted(&app->aux1, &app->aux2, &app->waiting);
    if (st != STATUS_OK) {
        print_status(app, st);
        return;
    }
    push_undo_action(app, UNDO_MERGE, 0, 0, UNDO_LOC_WAITING, NULL);
    log_event(app, EV_MERGE, 0, (int)app->waiting.count);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->merge_done);
    print_list_table(app, &app->waiting, S(app)->menu[6], 0);
}

static void op_kth(App *app) {
    int k_value = 0;
    size_t k = 0;
    Patient p;
    Status st;
    dashboard(app);
    (void)printf("%s[10] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[10], C(app, "\x1b[0m"));
    if (app->waiting.head == NULL) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->empty_waiting);
        return;
    }
    if (!read_int(app, S(app)->prompt_k, 1, (int)app->waiting.count, &k_value)) {
        return;
    }
    k = (size_t)k_value;
    st = list_kth_from_end(&app->waiting, k, &p);
    if (st != STATUS_OK) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"), S(app)->kth_invalid);
        return;
    }
    log_event(app, EV_KTH, p.id, (int)k);
    (void)printf(S(app)->kth_msg, k);
    (void)printf("\n");
    print_patient_record(app, &p, estimate_wait_for_id(app, &app->waiting, p.id, 0));
}

static void op_dedupe(App *app) {
    size_t removed = 0;
    dashboard(app);
    (void)printf("%s[11] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[11], C(app, "\x1b[0m"));
    removed = list_remove_duplicates(&app->waiting);
    removed += list_remove_duplicates(&app->aux1);
    removed += list_remove_duplicates(&app->aux2);
    removed += list_remove_duplicates(&app->history);
    if (removed > 0) {
        undo_clear(&app->undo);
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->undo_cleared);
    }
    log_event(app, EV_DEDUPE, 0, (int)removed);
    (void)printf("%s[%s]%s ", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"));
    (void)printf(S(app)->dedupe_done, removed);
    (void)printf("\n");
}

static void print_bar_ascii(int value, int max_value, int width) {
    int filled = 0;
    int i = 0;
    if (max_value <= 0 || width <= 0) {
        max_value = 1;
    }
    filled = (value * width) / max_value;
    if (value > 0 && filled == 0) {
        filled = 1;
    }
    if (filled > width) {
        filled = width;
    }
    (void)printf("[");
    for (i = 0; i < filled; i++) {
        (void)putchar('#');
    }
    for (i = filled; i < width; i++) {
        (void)putchar('.');
    }
    (void)printf("]");
}

static void op_stats(App *app) {
    Stats st;
    int level = 0;
    int i = 0;
    int max_service = 0;
    dashboard(app);
    (void)printf("%s[12] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[12], C(app, "\x1b[0m"));
    stats_compute(&app->waiting, &app->history, &st);
    log_event(app, EV_STATS, 0, (int)st.total_waiting);

    (void)printf("%s: %zu\n", S(app)->total_waiting_stats, st.total_waiting);
    (void)printf("%s: %zu\n", S(app)->total_taken, st.taken_in_charge);
    (void)printf("%s: %zu | %s: %zu\n\n", S(app)->in_consultation_label, st.in_consultation, S(app)->treated_label, st.treated);

    (void)printf("%s:\n", S(app)->per_level);
    for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
        (void)printf("  %sN%d %-9s%s ", level_color(app, level), level, S(app)->level_names[level], C(app, "\x1b[0m"));
        print_bar_ascii((int)st.per_level[level], (int)st.max_level_count, BAR_WIDTH);
        (void)printf(" %zu (%.1f%%)\n", st.per_level[level], st.percent[level]);
    }

    (void)printf("\n%s: ", S(app)->most_represented);
    if (st.total_waiting == 0) {
        (void)printf("%s\n", S(app)->none);
    } else {
        bool first = true;
        int tie_count = 0;
        for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
            if (st.level_is_max[level]) {
                tie_count++;
            }
        }
        for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
            if (st.level_is_max[level]) {
                if (!first) {
                    (void)printf(", ");
                }
                (void)printf("%sN%d %s%s (%zu)", level_color(app, level), level, S(app)->level_names[level], C(app, "\x1b[0m"), st.per_level[level]);
                first = false;
            }
        }
        (void)printf("\n");
        if (tie_count > 1) {
            (void)printf("  %s\n", S(app)->tie_note);
        }
    }

    (void)printf("\n%s (%s / %s):\n", S(app)->per_service, S(app)->waiting_short, S(app)->history_short);
    max_service = 0;
    for (i = 0; i < SERVICE_COUNT; i++) {
        int v = (int)(st.per_service_waiting[i] + st.per_service_history[i]);
        if (v > max_service) {
            max_service = v;
        }
    }
    for (i = 0; i < SERVICE_COUNT; i++) {
        int total = (int)(st.per_service_waiting[i] + st.per_service_history[i]);
        (void)printf("  %-18s ", S(app)->service_names[i]);
        print_bar_ascii(total, max_service, BAR_WIDTH);
        (void)printf(" %zu / %zu\n", st.per_service_waiting[i], st.per_service_history[i]);
    }
}

static void warn_cb(int line, LoadIssue issue, void *user) {
    App *app = (App *)user;
    const UiStrings *s = NULL;
    if (app == NULL) {
        return;
    }
    s = S(app);
    if (issue < 0 || issue >= LOAD_ISSUE_COUNT) {
        issue = LOAD_ISSUE_FIELD_COUNT;
    }
    (void)printf("%s[%s]%s ", C(app, "\x1b[33m"), s->warn, C(app, "\x1b[0m"));
    (void)printf(s->load_skipped, line, s->load_issues[issue]);
    (void)printf("\n");
}

static void op_save(App *app) {
    char path[MAX_LINE];
    char prompt[MAX_LINE];
    Status st;
    FILE *probe = NULL;

    dashboard(app);
    (void)printf("%s[13] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[13], C(app, "\x1b[0m"));
    (void)snprintf(prompt, sizeof(prompt), "%s [%s] : ", S(app)->prompt_path, DEFAULT_DATA_FILE);
    if (!read_line(app, prompt, path, sizeof(path))) {
        return;
    }
    if (path[0] == '\0') {
        (void)snprintf(path, sizeof(path), "%s", DEFAULT_DATA_FILE);
    }

    probe = fopen(path, "r");
    if (probe != NULL) {
        (void)fclose(probe);
        if (!confirm(app, S(app)->confirm_overwrite)) {
            (void)printf("%s\n", S(app)->cancelled);
            return;
        }
    }

    st = storage_save(path, &app->waiting, &app->history, &app->aux1, &app->aux2, app->seq, app->minutes);
    if (st != STATUS_OK) {
        (void)printf("%s[%s]%s ", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"));
        (void)printf(S(app)->file_open_error, path);
        (void)printf(" (%s)\n", S(app)->status_names[st]);
        return;
    }
    log_event(app, EV_SAVE, 0, (int)(app->waiting.count + app->history.count + app->aux1.count + app->aux2.count));
    (void)printf("%s[%s]%s ", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"));
    (void)printf(S(app)->saved_msg, path);
    (void)printf("\n");
}

static void op_load(App *app) {
    char path[MAX_LINE];
    char prompt[MAX_LINE];
    Status st;
    LoadReport report;

    dashboard(app);
    (void)printf("%s[14] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[14], C(app, "\x1b[0m"));

    if (app->waiting.count > 0 || app->history.count > 0 || app->aux1.count > 0 || app->aux2.count > 0) {
        if (!confirm(app, S(app)->confirm_replace)) {
            (void)printf("%s\n", S(app)->cancelled);
            return;
        }
    }

    (void)snprintf(prompt, sizeof(prompt), "%s [%s] : ", S(app)->prompt_path, DEFAULT_DATA_FILE);
    if (!read_line(app, prompt, path, sizeof(path))) {
        return;
    }
    if (path[0] == '\0') {
        (void)snprintf(path, sizeof(path), "%s", DEFAULT_DATA_FILE);
    }

    memset(&report, 0, sizeof(report));
    st = storage_load(path, &app->waiting, &app->history, &app->aux1, &app->aux2,
                      &app->seq, app->minutes, &report, warn_cb, app);
    if (st != STATUS_OK) {
        print_status(app, st);
        (void)printf("%s\n", S(app)->current_data_kept);
        return;
    }

    undo_clear(&app->undo);
    app_sync_next_id(app);
    log_event(app, EV_LOAD, 0, (int)(report.waiting_count + report.history_count));
    (void)printf("%s[%s]%s ", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"));
    (void)printf(S(app)->loaded_msg,
                 report.waiting_count, report.history_count,
                 report.aux1_count + report.aux2_count, report.skipped);
    (void)printf("\n");
    if (report.skipped > 0) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->load_partial);
    }
    (void)printf("%s\n", S(app)->undo_cleared);
}

static bool op_quit(App *app) {
    dashboard(app);
    (void)printf("%s[15] %s%s\n\n", C(app, "\x1b[1m"), S(app)->menu[15], C(app, "\x1b[0m"));
    if (!confirm(app, S(app)->confirm_quit)) {
        return false;
    }
    if (app->waiting.count > 0 || app->history.count > 0 || app->aux1.count > 0 || app->aux2.count > 0) {
        if (confirm(app, S(app)->offer_save)) {
            op_save(app);
            if (app->input_eof) {
                return true;
            }
            /* If save may have failed, ask to quit anyway. */
            if (confirm(app, S(app)->quit_anyway)) {
                return true;
            }
            return false;
        }
    }
    return true;
}

static void op_finish_consultation(App *app) {
    Patient p;
    Status st;
    dashboard(app);
    (void)printf("%s[F] %s%s\n\n", C(app, "\x1b[1m"), S(app)->bonus_finish, C(app, "\x1b[0m"));
    st = list_first_with_state(&app->history, STATE_CONSULTATION, &p);
    if (st != STATUS_OK) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->no_consultation);
        return;
    }
    st = list_set_state(&app->history, p.id, STATE_TRAITE);
    if (st != STATUS_OK) {
        print_status(app, st);
        return;
    }
    push_undo_action(app, UNDO_FINISH, p.id, 0, UNDO_LOC_HISTORY, &p);
    log_event(app, EV_FINISH, p.id, 0);
    p.state = STATE_TRAITE;
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->finished);
    print_patient_record(app, &p, -1);
}

static void op_visualize(App *app) {
    const Node *cur = NULL;
    dashboard(app);
    (void)printf("%s[V] %s%s\n\n", C(app, "\x1b[1m"), S(app)->visualize_title, C(app, "\x1b[0m"));
    log_event(app, EV_VISUALIZE, 0, (int)app->waiting.count);
    if (app->waiting.head == NULL) {
        (void)printf("head -> %s\n", S(app)->end_label);
        return;
    }
    (void)printf("head -> ");
    cur = app->waiting.head;
    while (cur != NULL) {
        (void)printf("%s[%s|N%d]%s -> ",
                     level_color(app, cur->patient.urgency),
                     cur->patient.name,
                     cur->patient.urgency,
                     C(app, "\x1b[0m"));
        cur = cur->next;
    }
    (void)printf("%s\n", S(app)->end_label);
    (void)printf("(%s: %zu)\n", S(app)->waiting_label, app->waiting.count);

    if (app->aux1.head != NULL || app->aux2.head != NULL) {
        (void)printf("\n%s\n", S(app)->list1_title);
        (void)printf("L1 -> ");
        cur = app->aux1.head;
        while (cur != NULL) {
            (void)printf("%s[%s|N%d]%s -> ", level_color(app, cur->patient.urgency), cur->patient.name, cur->patient.urgency, C(app, "\x1b[0m"));
            cur = cur->next;
        }
        (void)printf("%s\n", S(app)->end_label);

        (void)printf("%s\n", S(app)->list2_title);
        (void)printf("L2 -> ");
        cur = app->aux2.head;
        while (cur != NULL) {
            (void)printf("%s[%s|N%d]%s -> ", level_color(app, cur->patient.urgency), cur->patient.name, cur->patient.urgency, C(app, "\x1b[0m"));
            cur = cur->next;
        }
        (void)printf("%s\n", S(app)->end_label);
    }
}

static void op_history(App *app) {
    dashboard(app);
    (void)printf("%s[H] %s%s\n", C(app, "\x1b[1m"), S(app)->history_title, C(app, "\x1b[0m"));
    log_event(app, EV_HISTORY, 0, (int)app->history.count);
    print_list_table(app, &app->history, S(app)->history_title, -1);
}

static void op_log(App *app) {
    const LogEntry *cur = NULL;
    const UiStrings *s = S(app);
    size_t shown = 0;
    dashboard(app);
    (void)printf("%s[L] %s%s\n\n", C(app, "\x1b[1m"), s->log_title, C(app, "\x1b[0m"));
    if (app->log.head == NULL) {
        (void)printf("  (%s)\n", s->none);
        return;
    }
    cur = app->log.head;
    while (cur != NULL) {
        char tbuf[16];
        struct tm *tmv = localtime(&cur->at);
        if (tmv != NULL) {
            (void)snprintf(tbuf, sizeof(tbuf), "%02d:%02d:%02d", tmv->tm_hour, tmv->tm_min, tmv->tm_sec);
        } else {
            (void)snprintf(tbuf, sizeof(tbuf), "--:--:--");
        }
        (void)printf("  [%s] %-22s", tbuf, s->log_events[cur->event]);
        if (cur->patient_id > 0) {
            (void)printf(" #%d", cur->patient_id);
        }
        if (cur->detail != 0) {
            (void)printf(" (%d)", cur->detail);
        }
        (void)printf("\n");
        shown++;
        cur = cur->next;
    }
    (void)printf("\n  Total: %zu\n", shown);
}

static void op_language(App *app) {
    char line[MAX_LINE];
    dashboard(app);
    (void)printf("%s[I] %s%s\n\n", C(app, "\x1b[1m"), S(app)->bonus_lang, C(app, "\x1b[0m"));
    (void)printf("  1. Français\n  2. English\n");
    if (!read_line(app, "Choix / Choice: ", line, sizeof(line))) {
        return;
    }
    if (line[0] == '2' || line[0] == 'e' || line[0] == 'E') {
        app->lang = LANG_EN;
    } else if (line[0] == '1' || line[0] == 'f' || line[0] == 'F') {
        app->lang = LANG_FR;
    } else {
        (void)printf("%s\n", S(app)->invalid_choice);
        return;
    }
    log_event(app, EV_LANGUAGE, 0, (int)app->lang);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->lang_switched);
}

static void op_color(App *app) {
    app->color = !app->color;
    log_event(app, EV_COLOR, 0, app->color ? 1 : 0);
    dashboard(app);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), app->color ? S(app)->color_on : S(app)->color_off);
}

static void op_params(App *app) {
    int level = 0;
    dashboard(app);
    (void)printf("%s[P] %s%s\n\n", C(app, "\x1b[1m"), S(app)->minutes_title, C(app, "\x1b[0m"));
    for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
        char prompt[MAX_LINE];
        int value = 0;
        (void)snprintf(prompt, sizeof(prompt), S(app)->prompt_minutes, level, S(app)->level_names[level], app->minutes[level]);
        if (!read_optional_int(app, prompt, 1, 600, app->minutes[level], &value)) {
            return;
        }
        app->minutes[level] = value;
    }
    log_event(app, EV_CONFIG, 0, 0);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->minutes_updated);
    for (level = URGENCY_MIN; level <= URGENCY_MAX; level++) {
        (void)printf("  ");
        (void)printf(S(app)->minutes_per_level, level, S(app)->level_names[level], app->minutes[level]);
        (void)printf("\n");
    }
}

static void op_undo(App *app) {
    UndoRecord rec;
    Status st = STATUS_OK;
    dashboard(app);
    (void)printf("%s[U] %s%s\n\n", C(app, "\x1b[1m"), S(app)->bonus_undo, C(app, "\x1b[0m"));

    if (!undo_pop(&app->undo, &rec)) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->undo_empty);
        return;
    }

    switch (rec.type) {
        case UNDO_REGISTER:
            st = list_delete(&app->waiting, rec.patient_id);
            break;
        case UNDO_TAKE: {
            Patient p;
            st = list_delete_get(&app->history, rec.patient_id, &p);
            if (st == STATUS_OK) {
                p.state = STATE_ATTENTE;
                st = list_insert_sorted(&app->waiting, &p);
            }
            break;
        }
        case UNDO_DELETE: {
            List *target = &app->waiting;
            if (rec.location == UNDO_LOC_HISTORY) {
                target = &app->history;
                st = list_append(target, &rec.snapshot);
            } else {
                if (rec.location == UNDO_LOC_AUX1) target = &app->aux1;
                else if (rec.location == UNDO_LOC_AUX2) target = &app->aux2;
                else target = &app->waiting;
                st = list_insert_sorted(target, &rec.snapshot);
            }
            if (st == STATUS_OK) {
                app_record_id(app, rec.snapshot.id);
            }
            break;
        }
        case UNDO_URGENCY: {
            int dummy = 0;
            st = list_change_urgency(&app->waiting, rec.patient_id, rec.old_urgency, &dummy);
            break;
        }
        case UNDO_FINISH:
            st = list_set_state(&app->history, rec.patient_id, STATE_CONSULTATION);
            break;
        case UNDO_SPLIT:
            if (app->waiting.head != NULL) {
                st = STATUS_INVALID;
            } else {
                st = list_merge_sorted(&app->aux1, &app->aux2, &app->waiting);
            }
            break;
        case UNDO_MERGE:
            if (app->aux1.head != NULL || app->aux2.head != NULL) {
                st = STATUS_INVALID;
            } else {
                st = list_split_levels(&app->waiting, &app->aux1, &app->aux2);
            }
            break;
        case UNDO_NONE:
        default:
            st = STATUS_INVALID;
            break;
    }

    if (st != STATUS_OK) {
        /* Push record back so the user does not lose it unexpectedly. */
        (void)undo_push(&app->undo, &rec);
        (void)printf("%s[%s]%s %s (%s)\n", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"), S(app)->undo_fail, S(app)->status_names[st]);
        return;
    }

    log_event(app, EV_UNDO, rec.patient_id, (int)rec.type);
    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->undo_done);
}

static bool names_equal_first(const char *full, const char *first) {
    size_t i = 0;
    if (full == NULL || first == NULL) return false;
    while (first[i] != '\0') {
        if (full[i] == '\0' || full[i] != first[i]) {
            return false;
        }
        i++;
    }
    return full[i] == ' ' || full[i] == '\0';
}

void ui_run_demo(App *app, bool interactive) {
    const char *expected[5] = {"Sara", "Lina", "Amine", "Ali", "Yacine"};
    Patient p;
    const Node *cur = NULL;
    size_t i = 0;
    bool match = true;

    if (app == NULL) {
        return;
    }
    if (interactive) {
        if (app->waiting.count > 0 || app->history.count > 0 || app->aux1.count > 0 || app->aux2.count > 0) {
            if (!confirm(app, S(app)->confirm_demo)) {
                (void)printf("%s\n", S(app)->cancelled);
                return;
            }
        }
    }

    list_clear(&app->waiting);
    list_clear(&app->history);
    list_clear(&app->aux1);
    list_clear(&app->aux2);
    undo_clear(&app->undo);
    app->seq = 0;
    app->next_id = 1;

    /* Registration order: Ali, Sara, Amine, Lina, Yacine (as in assignment). */
    memset(&p, 0, sizeof(p));
    p.id = 1; (void)snprintf(p.name, sizeof(p.name), "%s", "Ali Benali"); p.arrival_minutes = 8 * 60; p.urgency = 3; p.service = SERVICE_CARDIOLOGIE; p.state = STATE_ATTENTE; p.seq = ++app->seq;
    (void)list_insert_sorted(&app->waiting, &p);
    p.id = 2; (void)snprintf(p.name, sizeof(p.name), "%s", "Sara Mansouri"); p.arrival_minutes = 8 * 60 + 5; p.urgency = 1; p.service = SERVICE_PEDIATRIE; p.state = STATE_ATTENTE; p.seq = ++app->seq;
    (void)list_insert_sorted(&app->waiting, &p);
    p.id = 3; (void)snprintf(p.name, sizeof(p.name), "%s", "Amine Cherif"); p.arrival_minutes = 8 * 60 + 10; p.urgency = 2; p.service = SERVICE_TRAUMATOLOGIE; p.state = STATE_ATTENTE; p.seq = ++app->seq;
    (void)list_insert_sorted(&app->waiting, &p);
    p.id = 4; (void)snprintf(p.name, sizeof(p.name), "%s", "Lina Haddad"); p.arrival_minutes = 8 * 60 + 15; p.urgency = 1; p.service = SERVICE_NEUROLOGIE; p.state = STATE_ATTENTE; p.seq = ++app->seq;
    (void)list_insert_sorted(&app->waiting, &p);
    p.id = 5; (void)snprintf(p.name, sizeof(p.name), "%s", "Yacine Bouzid"); p.arrival_minutes = 8 * 60 + 20; p.urgency = 3; p.service = SERVICE_RADIOLOGIE; p.state = STATE_ATTENTE; p.seq = ++app->seq;
    (void)list_insert_sorted(&app->waiting, &p);
    app_sync_next_id(app);

    log_event(app, EV_DEMO, 0, 5);

    dashboard(app);
    (void)printf("%s[D] %s%s\n", C(app, "\x1b[1m"), S(app)->demo_title, C(app, "\x1b[0m"));
    (void)printf("\n%s\n", "Enregistrement (ordre d'arrivée) : Ali(N3), Sara(N1), Amine(N2), Lina(N1), Yacine(N3)");
    print_list_table(app, &app->waiting, S(app)->menu[6], 0);

    (void)printf("\n%s\n", S(app)->demo_expected);
    (void)printf("Ordre obtenu   : ");
    cur = app->waiting.head;
    i = 0;
    while (cur != NULL) {
        if (i > 0) {
            (void)printf(", ");
        }
        (void)printf("%s", cur->patient.name);
        if (i >= 5 || !names_equal_first(cur->patient.name, expected[i])) {
            match = false;
        }
        cur = cur->next;
        i++;
    }
    (void)printf("\n");
    if (i != 5) {
        match = false;
    }
    if (match) {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[32m"), S(app)->ok, C(app, "\x1b[0m"), S(app)->demo_match);
    } else {
        (void)printf("%s[%s]%s %s\n", C(app, "\x1b[31m"), S(app)->err, C(app, "\x1b[0m"), S(app)->demo_mismatch);
    }
}

static void print_menu(const App *app) {
    const UiStrings *s = S(app);
    int i = 0;
    dashboard(app);
    (void)printf("%s%s%s\n", C(app, "\x1b[1m"), s->menu_title, C(app, "\x1b[0m"));
    for (i = 1; i <= 15; i++) {
        (void)printf(" %s%2d%s. %s\n", C(app, "\x1b[36m"), i, C(app, "\x1b[0m"), s->menu[i]);
    }
    (void)printf("\n%s%s:%s ", C(app, "\x1b[1m"), s->bonus_title, C(app, "\x1b[0m"));
    (void)printf("[L]%s  [U]%s  [D]%s  [V]%s  [F]%s\n", s->bonus_log, s->bonus_undo, s->bonus_demo, s->bonus_visualize, s->bonus_finish);
    (void)printf("                [H]%s  [I]%s  [C]%s  [P]%s\n", s->bonus_history, s->bonus_lang, s->bonus_color, s->bonus_params);
    print_rule(app, '-', 80);
}

static void dispatch(App *app, const char *choice) {
    if (strcmp(choice, "1") == 0) { op_register(app); return; }
    if (strcmp(choice, "2") == 0) { op_take_charge(app); return; }
    if (strcmp(choice, "3") == 0) { op_delete(app); return; }
    if (strcmp(choice, "4") == 0) { op_change_urgency(app); return; }
    if (strcmp(choice, "5") == 0) { op_search(app); return; }
    if (strcmp(choice, "6") == 0) { op_display(app); return; }
    if (strcmp(choice, "7") == 0) { op_count(app); return; }
    if (strcmp(choice, "8") == 0) { op_split(app); return; }
    if (strcmp(choice, "9") == 0) { op_merge(app); return; }
    if (strcmp(choice, "10") == 0) { op_kth(app); return; }
    if (strcmp(choice, "11") == 0) { op_dedupe(app); return; }
    if (strcmp(choice, "12") == 0) { op_stats(app); return; }
    if (strcmp(choice, "13") == 0) { op_save(app); return; }
    if (strcmp(choice, "14") == 0) { op_load(app); return; }

    if (strcmp(choice, "L") == 0 || strcmp(choice, "l") == 0) { op_log(app); return; }
    if (strcmp(choice, "U") == 0 || strcmp(choice, "u") == 0) { op_undo(app); return; }
    if (strcmp(choice, "D") == 0 || strcmp(choice, "d") == 0) { ui_run_demo(app, true); return; }
    if (strcmp(choice, "V") == 0 || strcmp(choice, "v") == 0) { op_visualize(app); return; }
    if (strcmp(choice, "F") == 0 || strcmp(choice, "f") == 0) { op_finish_consultation(app); return; }
    if (strcmp(choice, "H") == 0 || strcmp(choice, "h") == 0) { op_history(app); return; }
    if (strcmp(choice, "I") == 0 || strcmp(choice, "i") == 0) { op_language(app); return; }
    if (strcmp(choice, "C") == 0 || strcmp(choice, "c") == 0) { op_color(app); return; }
    if (strcmp(choice, "P") == 0 || strcmp(choice, "p") == 0) { op_params(app); return; }

    (void)printf("%s[%s]%s %s\n", C(app, "\x1b[33m"), S(app)->warn, C(app, "\x1b[0m"), S(app)->invalid_choice);
}

int ui_run(App *app) {
    char line[MAX_LINE];
    if (app == NULL) {
        return 1;
    }
    while (!app->input_eof) {
        print_menu(app);
        (void)printf("%s: ", S(app)->prompt_choice);
        (void)fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            app->input_eof = true;
            (void)printf("\n%s\n", S(app)->eof_msg);
            break;
        }
        {
            size_t len = strlen(line);
            if (len > 0 && line[len - 1] != '\n' && !feof(stdin)) {
                int ch = 0;
                while ((ch = getchar()) != '\n' && ch != EOF) { }
                if (ch == EOF) {
                    app->input_eof = true;
                }
            }
        }
        trim(line);
        if (line[0] == '\0') {
            continue;
        }

        if (strcmp(line, "15") == 0 || strcmp(line, "Q") == 0 || strcmp(line, "q") == 0) {
            if (op_quit(app)) {
                (void)printf("%s\n", S(app)->quit_bye);
                return 0;
            }
            continue;
        }

        dispatch(app, line);
        if (!app->input_eof) {
            ui_pause(app);
        }
    }
    return 0;
}
