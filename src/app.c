#include "app.h"

void app_init(App *app) {
    if (app == NULL) {
        return;
    }
    list_init(&app->waiting);
    list_init(&app->history);
    list_init(&app->aux1);
    list_init(&app->aux2);
    app->seq = 0UL;
    app->minutes[0] = 0;
    app->minutes[1] = 20;
    app->minutes[2] = 15;
    app->minutes[3] = 10;
    app->lang = LANG_FR;
    app->color = true;
    app->input_eof = false;
    undo_init(&app->undo);
    log_init(&app->log);
}

void app_destroy(App *app) {
    if (app == NULL) {
        return;
    }
    list_clear(&app->waiting);
    list_clear(&app->history);
    list_clear(&app->aux1);
    list_clear(&app->aux2);
    undo_clear(&app->undo);
    log_clear(&app->log);
    app->seq = 0UL;
}
