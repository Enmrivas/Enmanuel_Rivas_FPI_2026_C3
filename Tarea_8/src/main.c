#include "db.h"
#include "json.h"
#include "screens.h"
#include "ui.h"
#include "util.h"

#include <stdio.h>

#ifndef _WIN32
#include <signal.h>
#endif

#define DATA_FILE "biblioteca.json"

#ifndef _WIN32
static void restore_terminal_on_signal(int signal_number)
{
    ui_shutdown();
    signal(signal_number, SIG_DFL);
    raise(signal_number);
}
#endif

int main(void)
{
    Library library;
    char ui_error[DB_ERROR_SIZE];

    if (!ui_init(ui_error, sizeof(ui_error))) {
        fprintf(stderr, "Error: %s\n", ui_error);
        return 1;
    }
#ifndef _WIN32
    signal(SIGINT, restore_terminal_on_signal);
    signal(SIGTERM, restore_terminal_on_signal);
    signal(SIGHUP, restore_terminal_on_signal);
#endif

    library_init(&library);
    if (file_exists(DATA_FILE)) {
        char error[DB_ERROR_SIZE];

        if (!json_load_library(DATA_FILE, &library, error, sizeof(error))) {
            char message[768];

            snprintf(message, sizeof(message),
                     "No se pudo cargar %s:\n%s\n\nEl archivo se conserva intacto. "
                     "Corrigelo o restaura biblioteca.json.bak antes de volver a iniciar.",
                     DATA_FILE, error);
            ui_message("Error al cargar los datos", message, true);
            library_free(&library);
            ui_shutdown();
            return 1;
        }
    }

    screens_run(&library, DATA_FILE);
    ui_shutdown();
    library_free(&library);
    return 0;
}
