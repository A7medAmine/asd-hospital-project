#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#endif

#include "app.h"
#include "ui.h"

static bool stdout_is_tty(void) {
#ifdef _WIN32
    DWORD mode = 0;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == INVALID_HANDLE_VALUE || h == NULL) {
        return false;
    }
    return GetConsoleMode(h, &mode) != 0;
#else
    return isatty(STDOUT_FILENO) == 1;
#endif
}

static bool enable_windows_vt(void) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h == INVALID_HANDLE_VALUE || h == NULL) {
        return false;
    }
    if (!GetConsoleMode(h, &mode)) {
        return false;
    }
    return SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    return true;
#endif
}

static void print_usage(const char *prog) {
    (void)printf("Usage: %s [--demo] [--no-color] [--lang fr|en]\n", prog);
}

int main(int argc, char **argv) {
    App app;
    bool no_color = false;
    bool demo = false;
    int i = 1;
    Lang lang = LANG_FR;

    while (i < argc) {
        if (strcmp(argv[i], "--no-color") == 0) {
            no_color = true;
        } else if (strcmp(argv[i], "--demo") == 0) {
            demo = true;
        } else if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            i++;
            if (strcmp(argv[i], "en") == 0 || strcmp(argv[i], "EN") == 0) {
                lang = LANG_EN;
            } else {
                lang = LANG_FR;
            }
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            print_usage(argv[0]);
            return 1;
        }
        i++;
    }

    app_init(&app);
    app.lang = lang;
    app.color = false;
    if (!no_color && stdout_is_tty()) {
        if (enable_windows_vt()) {
            app.color = true;
        }
    }
    if (no_color) {
        app.color = false;
    }

    if (demo) {
        ui_run_demo(&app, false);
        app_destroy(&app);
        return 0;
    }

    ui_run(&app);
    app_destroy(&app);
    return 0;
}
