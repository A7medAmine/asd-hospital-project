#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include "list.h"
#include "log.h"
#include "undo.h"

typedef enum {
    LANG_FR = 0,
    LANG_EN,
    LANG_COUNT
} Lang;

typedef struct {
    List waiting;
    List history;
    List aux1;
    List aux2;
    unsigned long seq;
    int next_id;
    int minutes[URGENCY_MAX + 1];
    Lang lang;
    bool color;
    bool input_eof;
    UndoStack undo;
    LogList log;
} App;

void app_init(App *app);
void app_destroy(App *app);
bool app_id_exists(const App *app, int id);
int app_next_id(const App *app);
void app_record_id(App *app, int id);
void app_sync_next_id(App *app);

#endif
