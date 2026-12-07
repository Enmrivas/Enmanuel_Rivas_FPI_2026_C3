#include "ui.h"

#include "dates.h"
#include "util.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

static bool g_active = false;
static int g_width = UI_MIN_WIDTH;
static int g_height = UI_MIN_HEIGHT;

#ifdef _WIN32
static HANDLE g_output = INVALID_HANDLE_VALUE;
static HANDLE g_input = INVALID_HANDLE_VALUE;
static DWORD g_saved_output_mode = 0;
static DWORD g_saved_input_mode = 0;
static UINT g_saved_codepage = 0;
#else
static struct termios g_saved_termios;
static bool g_termios_saved = false;
#endif

static void ui_update_size(void)
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;

    if (g_output != INVALID_HANDLE_VALUE &&
        GetConsoleScreenBufferInfo(g_output, &info)) {
        g_width = (int)(info.srWindow.Right - info.srWindow.Left + 1);
        g_height = (int)(info.srWindow.Bottom - info.srWindow.Top + 1);
    }
#else
    struct winsize size;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
        size.ws_col > 0 && size.ws_row > 0) {
        g_width = (int)size.ws_col;
        g_height = (int)size.ws_row;
    }
#endif
    if (g_width < 1) {
        g_width = UI_MIN_WIDTH;
    }
    if (g_height < 1) {
        g_height = UI_MIN_HEIGHT;
    }
}

bool ui_init(char *err, size_t err_size)
{
    if (g_active) {
        return true;
    }
#ifdef _WIN32
    g_output = GetStdHandle(STD_OUTPUT_HANDLE);
    g_input = GetStdHandle(STD_INPUT_HANDLE);
    if (g_output == INVALID_HANDLE_VALUE || g_input == INVALID_HANDLE_VALUE) {
        format_error(err, err_size, "No se pudo acceder a la consola.");
        return false;
    }
    if (!GetConsoleMode(g_output, &g_saved_output_mode) ||
        !GetConsoleMode(g_input, &g_saved_input_mode)) {
        format_error(err, err_size, "No se pudo leer el modo de la consola.");
        return false;
    }
    if (!SetConsoleMode(g_output,
                        g_saved_output_mode |
                            ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        format_error(err, err_size,
                     "La consola no soporta secuencias ANSI/VT. Usa Windows 10 o superior.");
        return false;
    }
    if (!SetConsoleMode(g_input,
                        g_saved_input_mode &
                            ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT |
                              ENABLE_PROCESSED_INPUT))) {
        format_error(err, err_size, "No se pudo configurar la entrada de la consola.");
        SetConsoleMode(g_output, g_saved_output_mode);
        return false;
    }
    g_saved_codepage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#else
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        format_error(err, err_size,
                     "La entrada y la salida deben ser una terminal interactiva.");
        return false;
    }
    if (tcgetattr(STDIN_FILENO, &g_saved_termios) != 0) {
        format_error(err, err_size, "No se pudo leer la configuracion del terminal.");
        return false;
    }
    {
        struct termios raw = g_saved_termios;
        raw.c_lflag &= ~(ICANON | ECHO | ISIG);
        raw.c_iflag &= ~(IXON | ICRNL);
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
            format_error(err, err_size, "No se pudo configurar el terminal.");
            return false;
        }
        g_termios_saved = true;
    }
#endif
    fputs("\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H", stdout);
    fflush(stdout);
    g_active = true;
    atexit(ui_shutdown);
    ui_update_size();
    return true;
}

void ui_shutdown(void)
{
    if (!g_active) {
        return;
    }
    fputs("\x1b[0m\x1b[?25h\x1b[?1049l", stdout);
    fflush(stdout);
#ifdef _WIN32
    if (g_input != INVALID_HANDLE_VALUE) {
        SetConsoleMode(g_input, g_saved_input_mode);
    }
    if (g_output != INVALID_HANDLE_VALUE) {
        SetConsoleMode(g_output, g_saved_output_mode);
    }
    if (g_saved_codepage != 0) {
        SetConsoleOutputCP(g_saved_codepage);
    }
#else
    if (g_termios_saved) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_saved_termios);
        g_termios_saved = false;
    }
#endif
    g_active = false;
}

int ui_width(void)
{
    return g_width;
}

int ui_height(void)
{
    return g_height;
}

bool ui_size_ok(void)
{
    ui_update_size();
    return g_width >= UI_MIN_WIDTH && g_height >= UI_MIN_HEIGHT;
}

bool ui_wait_size(void)
{
    for (;;) {
        UiEvent event;
        int box_width;
        int box_height = 8;
        int box_row;
        int box_col;

        if (ui_size_ok()) {
            return true;
        }
        ui_clear();
        box_width = g_width - 6;
        if (box_width > 70) {
            box_width = 70;
        }
        if (box_width < 20) {
            box_width = g_width > 4 ? g_width - 4 : 1;
        }
        box_row = (g_height - box_height) / 2 + 1;
        box_col = (g_width - box_width) / 2 + 1;
        if (box_row < 1) {
            box_row = 1;
        }
        if (box_col < 1) {
            box_col = 1;
        }
        ui_draw_box(box_row, box_col, box_height, box_width,
                    "Terminal pequena");
        ui_set_color(UI_COLOR_ERROR);
        {
            char required[128];
            snprintf(required, sizeof(required),
                     "Se requieren al menos %dx%d columnas.", UI_MIN_WIDTH,
                     UI_MIN_HEIGHT);
            ui_draw_wrapped(box_row + 2, box_col + 2, box_width - 4, required,
                            1);
        }
        ui_draw_textf(box_row + 3, box_col + 2, "Tamano actual: %dx%d.",
                      g_width, g_height);
        ui_reset_color();
        ui_draw_wrapped(box_row + 5, box_col + 2, box_width - 4,
                        "Ajusta la ventana o pulsa Esc.", 1);
        ui_flush();
        event = ui_read_key();
        if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
            return false;
        }
    }
}

void ui_clear(void)
{
    ui_update_size();
    fputs("\x1b[2J\x1b[H", stdout);
}

void ui_flush(void)
{
    fflush(stdout);
}

void ui_move(int row, int col)
{
    if (row < 1) {
        row = 1;
    }
    if (col < 1) {
        col = 1;
    }
    printf("\x1b[%d;%dH", row, col);
}

void ui_set_color(UiColor color)
{
    switch (color) {
        case UI_COLOR_TITLE:
            fputs("\x1b[1;36m", stdout);
            break;
        case UI_COLOR_SUCCESS:
            fputs("\x1b[1;32m", stdout);
            break;
        case UI_COLOR_ERROR:
            fputs("\x1b[1;31m", stdout);
            break;
        case UI_COLOR_WARNING:
            fputs("\x1b[1;33m", stdout);
            break;
        case UI_COLOR_SELECTED:
            fputs("\x1b[7m", stdout);
            break;
        case UI_COLOR_DIM:
            fputs("\x1b[2m", stdout);
            break;
        default:
            fputs("\x1b[0m", stdout);
            break;
    }
}

void ui_reset_color(void)
{
    fputs("\x1b[0m", stdout);
}

void ui_draw_text(int row, int col, const char *text)
{
    ui_move(row, col);
    fputs(text != NULL ? text : "", stdout);
}

void ui_draw_textf(int row, int col, const char *fmt, ...)
{
    char buffer[2048];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    buffer[sizeof(buffer) - 1] = '\0';
    ui_draw_text(row, col, buffer);
}

void ui_draw_hline(int row, int col, int width)
{
    int i;

    ui_move(row, col);
    for (i = 0; i < width; i++) {
        fputs("─", stdout);
    }
}

void ui_clear_row(int row)
{
    int i;

    ui_move(row, 1);
    for (i = 0; i < g_width; i++) {
        fputc(' ', stdout);
    }
}

void ui_draw_box(int row, int col, int height, int width, const char *title)
{
    int i;

    if (height < 3 || width < 4) {
        return;
    }
    ui_move(row, col);
    fputs("┌", stdout);
    for (i = 0; i < width - 2; i++) {
        fputs("─", stdout);
    }
    fputs("┐", stdout);
    for (i = 1; i < height - 1; i++) {
        ui_move(row + i, col);
        fputs("│", stdout);
        ui_move(row + i, col + width - 1);
        fputs("│", stdout);
    }
    ui_move(row + height - 1, col);
    fputs("└", stdout);
    for (i = 0; i < width - 2; i++) {
        fputs("─", stdout);
    }
    fputs("┘", stdout);
    if (title != NULL && title[0] != '\0' && width > 6) {
        char buffer[128];
        utf8_copy(buffer, sizeof(buffer), title, (size_t)(width - 6));
        ui_set_color(UI_COLOR_TITLE);
        ui_draw_textf(row, col + 2, " %s ", buffer);
        ui_reset_color();
    }
}

void ui_draw_header(const char *section, const char *status)
{
    Date today = date_today();
    char date_text[11];
    int status_col;

    date_format(today, date_text);
    ui_set_color(UI_COLOR_TITLE);
    ui_draw_text(1, 2, "Biblioteca ITLA");
    ui_reset_color();
    ui_draw_text(1, g_width - 12, date_text);
    ui_draw_hline(2, 1, g_width);
    if (section != NULL && section[0] != '\0') {
        ui_set_color(UI_COLOR_DIM);
        ui_draw_text(3, 2, section);
        ui_reset_color();
    }
    if (status != NULL && status[0] != '\0') {
        status_col = g_width - (int)utf8_strlen(status) - 1;
        if (status_col < 2) {
            status_col = 2;
        }
        ui_set_color(UI_COLOR_WARNING);
        ui_draw_text(3, status_col, status);
        ui_reset_color();
    }
}

void ui_draw_footer(const char *help, const char *status)
{
    int row = g_height;
    int status_col = g_width + 1;
    int help_width = g_width - 3;

    ui_clear_row(row);
    if (status != NULL && status[0] != '\0') {
        status_col = g_width - (int)utf8_strlen(status) - 1;
        if (status_col < 2) {
            status_col = 2;
        }
        help_width = status_col - 3;
        if (help_width < 0) {
            help_width = 0;
        }
    }
    if (help != NULL && help[0] != '\0' && help_width > 0) {
        char buffer[512];
        utf8_copy(buffer, sizeof(buffer), help, (size_t)help_width);
        ui_set_color(UI_COLOR_DIM);
        ui_draw_text(row, 2, buffer);
        ui_reset_color();
    }
    if (status != NULL && status[0] != '\0') {
        ui_set_color(UI_COLOR_WARNING);
        ui_draw_text(row, status_col, status);
        ui_reset_color();
    }
}

void ui_draw_wrapped(int row, int col, int width, const char *text, int max_lines)
{
    const char *p = text != NULL ? text : "";
    int line = 0;
    int used = 0;

    if (width < 1) {
        return;
    }
    while (*p != '\0' && line < max_lines) {
        uint32_t code;
        int length;
        char encoded[4];

        if (*p == '\n') {
            line++;
            used = 0;
            p++;
            continue;
        }
        length = utf8_decode(p, &code);
        if (length < 1) {
            length = 1;
            code = (unsigned char)*p;
        }
        if (used >= width) {
            line++;
            used = 0;
            if (line >= max_lines) {
                break;
            }
        }
        memcpy(encoded, p, (size_t)length);
        encoded[length] = '\0';
        if (used == 0) {
            ui_move(row + line, col);
        }
        fputs(encoded, stdout);
        used++;
        p += length;
    }
}

static void ui_message_box(const char *title, const char *message, bool error,
                           const char *footer)
{
    int box_width = g_width - 8;
    int box_height = 12;
    int box_row;
    int box_col;

    if (box_width > 76) {
        box_width = 76;
    }
    if (box_width < 20) {
        box_width = g_width > 4 ? g_width - 4 : 1;
    }
    box_row = (g_height - box_height) / 2 + 1;
    box_col = (g_width - box_width) / 2 + 1;
    ui_clear();
    ui_draw_box(box_row, box_col, box_height, box_width, title);
    if (error) {
        ui_set_color(UI_COLOR_ERROR);
    }
    ui_draw_wrapped(box_row + 2, box_col + 3, box_width - 6, message, 6);
    ui_reset_color();
    ui_set_color(UI_COLOR_DIM);
    ui_draw_text(box_row + box_height - 2, box_col + 3, footer);
    ui_reset_color();
    ui_flush();
}

void ui_message(const char *title, const char *message, bool error)
{
    UiEvent event;

    ui_message_box(title, message, error, "Enter o Esc para continuar");
    for (;;) {
        event = ui_read_key();
        if (event.key == UI_KEY_ENTER || event.key == UI_KEY_ESCAPE ||
            event.key == UI_KEY_CTRL_C) {
            return;
        }
    }
}

bool ui_confirm(const char *title, const char *message)
{
    UiEvent event;

    ui_message_box(title, message, false, "S = si    N = no    Esc = cancelar");
    for (;;) {
        event = ui_read_key();
        if (event.key == UI_KEY_CHAR) {
            if (event.ch == 's' || event.ch == 'S') {
                return true;
            }
            if (event.ch == 'n' || event.ch == 'N') {
                return false;
            }
        }
        if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
            return false;
        }
    }
}

static size_t ui_prefix_chars(const char *text, size_t bytes)
{
    size_t count = 0;
    size_t used = 0;

    while (used < bytes && text[used] != '\0') {
        uint32_t code;
        int length = utf8_decode(text + used, &code);
        if (length < 1) {
            length = 1;
        }
        used += (size_t)length;
        count++;
    }
    return count;
}

static void ui_draw_cell(int row, int col, int width, const char *text,
                         bool selected)
{
    char buffer[512];
    int used;
    int i;

    utf8_copy(buffer, sizeof(buffer), text != NULL ? text : "", (size_t)width);
    used = (int)utf8_strlen(buffer);
    if (selected) {
        ui_set_color(UI_COLOR_SELECTED);
    }
    ui_draw_text(row, col, buffer);
    for (i = used; i < width; i++) {
        fputc(' ', stdout);
    }
    if (selected) {
        ui_reset_color();
    }
}

int ui_menu(const char *title, const char *subtitle,
            const char *const *items, size_t count, const char *footer)
{
    size_t selected = 0;
    int box_width;
    int box_height;
    int box_row;
    int box_col;

    if (count == 0) {
        return -1;
    }
    for (;;) {
        size_t i;

        if (!ui_wait_size()) {
            return -1;
        }
        ui_clear();
        ui_draw_header(title, subtitle);
        box_width = g_width - 12;
        if (box_width > 60) {
            box_width = 60;
        }
        box_height = (int)count * 2 + 4;
        if (box_height > g_height - 4) {
            box_height = g_height - 4;
        }
        box_row = 4;
        if (box_row < 1) {
            box_row = 1;
        }
        box_col = (g_width - box_width) / 2 + 1;
        ui_draw_box(box_row, box_col, box_height, box_width, title);
        for (i = 0; i < count; i++) {
            int row = box_row + 2 + (int)i * 2;
            if (i == selected) {
                int j;
                ui_set_color(UI_COLOR_SELECTED);
                ui_move(row, box_col + 1);
                for (j = 0; j < box_width - 2; j++) {
                    fputc(' ', stdout);
                }
                ui_move(row, box_col + 2);
                printf("> %s", items[i]);
                ui_reset_color();
            } else {
                ui_move(row, box_col + 2);
                printf("  %s", items[i]);
            }
        }
        ui_draw_footer(footer, NULL);
        ui_flush();

        {
            UiEvent event = ui_read_key();
            if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
                return -1;
            }
            if (event.key == UI_KEY_UP) {
                selected = selected == 0 ? count - 1 : selected - 1;
            } else if (event.key == UI_KEY_DOWN) {
                selected = (selected + 1) % count;
            } else if (event.key == UI_KEY_ENTER) {
                return (int)selected;
            }
        }
    }
}

void ui_table_header(const UiTable *table, int row, int col, int width)
{
    int i;
    int x = col;

    if (table == NULL) {
        return;
    }
    ui_draw_hline(row, col, width);
    for (i = 0; i < table->columns; i++) {
        ui_draw_cell(row + 1, x, table->widths[i],
                     table->headers[i] != NULL ? table->headers[i] : "", false);
        x += table->widths[i];
        if (i + 1 < table->columns && x <= col + width) {
            ui_draw_text(row + 1, x, "│");
            x++;
        }
    }
    ui_draw_hline(row + 2, col, width);
}

void ui_table_row(const UiTable *table, int row, int col, int width,
                  const char *const *cells, bool selected)
{
    int i;
    int x = col;

    if (table == NULL) {
        return;
    }
    if (selected) {
        ui_clear_row(row);
    }
    for (i = 0; i < table->columns; i++) {
        ui_draw_cell(row, x, table->widths[i],
                     cells[i] != NULL ? cells[i] : "", selected);
        x += table->widths[i];
        if (i + 1 < table->columns && x <= col + width) {
            if (selected) {
                ui_set_color(UI_COLOR_SELECTED);
            }
            ui_draw_text(row, x, "│");
            if (selected) {
                ui_reset_color();
            }
            x++;
        }
    }
    if (selected && x < col + width) {
        ui_set_color(UI_COLOR_SELECTED);
        ui_move(row, x);
        while (x < col + width) {
            fputc(' ', stdout);
            x++;
        }
        ui_reset_color();
    }
}

void ui_table_empty(const char *message, int row, int col, int width)
{
    char buffer[256];
    int text_width;
    int start;

    utf8_copy(buffer, sizeof(buffer), message != NULL ? message : "",
              (size_t)(width > 0 ? width : 1));
    text_width = (int)utf8_strlen(buffer);
    start = col + (width - text_width) / 2;
    if (start < col) {
        start = col;
    }
    ui_set_color(UI_COLOR_DIM);
    ui_draw_text(row, start, buffer);
    ui_reset_color();
}

static void ui_form_draw(const char *title, const char *subtitle,
                         UiField *fields, size_t count, size_t selected,
                         size_t cursor, const char *error_message,
                         int error_field)
{
    int box_width = g_width - 8;
    int box_height = (int)count * 2 + 7;
    int box_row = 4;
    int box_col;
    int value_col;
    int value_width;
    size_t i;

    if (box_width > 76) {
        box_width = 76;
    }
    if (box_height > g_height - 4) {
        box_height = g_height - 4;
    }
    if (box_height < 7) {
        box_height = 7;
    }
    box_col = (g_width - box_width) / 2 + 1;
    value_col = box_col + 23;
    value_width = box_width - 25;
    if (value_width < 8) {
        value_width = 8;
    }

    ui_clear();
    ui_draw_header(title, subtitle);
    ui_draw_box(box_row, box_col, box_height, box_width, title);
    for (i = 0; i < count; i++) {
        int row = box_row + 2 + (int)i * 2;
        char label[128];
        char display[512];
        int display_width;
        int used;
        int j;

        if (row >= box_row + box_height - 2) {
            break;
        }
        utf8_copy(label, sizeof(label), fields[i].label != NULL
                                          ? fields[i].label
                                          : "",
                  (size_t)(value_col - box_col - 4));
        if (i == selected) {
            ui_set_color(UI_COLOR_TITLE);
            ui_draw_text(row, box_col + 2, ">");
            ui_reset_color();
        } else if ((int)i == error_field) {
            ui_set_color(UI_COLOR_ERROR);
            ui_draw_text(row, box_col + 2, "!");
            ui_reset_color();
        } else {
            ui_draw_text(row, box_col + 2, " ");
        }
        if ((int)i == error_field) {
            ui_set_color(UI_COLOR_ERROR);
        }
        ui_draw_textf(row, box_col + 4, "%s%s", label,
                      fields[i].required ? " *" : "");
        if ((int)i == error_field) {
            ui_reset_color();
        }
        if (i == selected) {
            ui_set_color(UI_COLOR_SELECTED);
        }
        utf8_copy(display, sizeof(display), fields[i].value,
                  (size_t)value_width);
        display_width = (int)utf8_strlen(display);
        ui_draw_text(row, value_col, display);
        for (j = display_width; j < value_width; j++) {
            fputc(' ', stdout);
        }
        if (i == selected) {
            ui_reset_color();
        }
        used = (int)ui_prefix_chars(fields[i].value, cursor);
        if (used > value_width) {
            used = value_width;
        }
        if (i == selected && used < value_width) {
            ui_set_color(UI_COLOR_WARNING);
            ui_move(row, value_col + used);
            if (fields[i].value[cursor] != '\0') {
                uint32_t code;
                int length = utf8_decode(fields[i].value + cursor, &code);
                char encoded[4];
                if (length < 1) {
                    length = 1;
                }
                memcpy(encoded, fields[i].value + cursor, (size_t)length);
                encoded[length] = '\0';
                fputs(encoded, stdout);
            } else {
                fputc('_', stdout);
            }
            ui_reset_color();
        }
    }
    if (error_message != NULL && error_message[0] != '\0' &&
        box_height > 6) {
        ui_set_color(UI_COLOR_ERROR);
        ui_draw_wrapped(box_row + box_height - 4, box_col + 3,
                        box_width - 6, error_message, 2);
        ui_reset_color();
    }
    ui_draw_footer("Flechas/Tab: campo  Izq/Der: cursor  Enter: guardar  Esc: cancelar",
                   NULL);
    ui_flush();
}

bool ui_form(const char *title, const char *subtitle,
             UiField *fields, size_t count, const char *error_message,
             int error_field)
{
    size_t selected = 0;
    size_t cursor = 0;

    if (fields == NULL || count == 0) {
        return false;
    }
    if (error_field >= 0 && (size_t)error_field < count) {
        selected = (size_t)error_field;
    }
    cursor = strlen(fields[selected].value);
    for (;;) {
        UiEvent event;

        if (!ui_wait_size()) {
            return false;
        }
        ui_form_draw(title, subtitle, fields, count, selected, cursor,
                     error_message, error_field);
        event = ui_read_key();
        if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
            return false;
        }
        if (event.key == UI_KEY_ENTER) {
            if (selected + 1 < count) {
                selected++;
                cursor = strlen(fields[selected].value);
            } else {
                return true;
            }
            continue;
        }
        if (event.key == UI_KEY_CTRL_S) {
            return true;
        }
        if (event.key == UI_KEY_UP) {
            selected = selected == 0 ? count - 1 : selected - 1;
            cursor = strlen(fields[selected].value);
            continue;
        }
        if (event.key == UI_KEY_DOWN || event.key == UI_KEY_TAB) {
            selected = (selected + 1) % count;
            cursor = strlen(fields[selected].value);
            continue;
        }
        if (event.key == UI_KEY_LEFT) {
            cursor = (size_t)(utf8_prev(fields[selected].value,
                                        fields[selected].value + cursor) -
                              fields[selected].value);
            continue;
        }
        if (event.key == UI_KEY_RIGHT) {
            cursor = (size_t)(utf8_next(fields[selected].value + cursor) -
                              fields[selected].value);
            continue;
        }
        if (event.key == UI_KEY_HOME) {
            cursor = 0;
            continue;
        }
        if (event.key == UI_KEY_END) {
            cursor = strlen(fields[selected].value);
            continue;
        }
        if (event.key == UI_KEY_BACKSPACE) {
            char *value = fields[selected].value;
            char *previous;
            size_t length;

            if (cursor == 0) {
                continue;
            }
            previous = (char *)utf8_prev(value, value + cursor);
            length = strlen(value);
            memmove(previous, value + cursor, length - cursor + 1);
            cursor = (size_t)(previous - value);
            continue;
        }
        if (event.key == UI_KEY_DELETE) {
            char *value = fields[selected].value;
            char *next;
            size_t length;

            if (value[cursor] == '\0') {
                continue;
            }
            next = (char *)utf8_next(value + cursor);
            length = strlen(value);
            memmove(value + cursor, next, length - (size_t)(next - value) + 1);
            continue;
        }
        if (event.key == UI_KEY_CHAR && (unsigned char)event.ch >= 32) {
            char *value = fields[selected].value;
            size_t length = strlen(value);

            if (length + 1 < fields[selected].capacity) {
                memmove(value + cursor + 1, value + cursor,
                        length - cursor + 1);
                value[cursor] = event.ch;
                cursor++;
            }
        }
    }
}

bool ui_prompt_text(const char *title, const char *label,
                    const char *initial, char *out, size_t size)
{
    UiField field;

    if (out == NULL || size == 0) {
        return false;
    }
    snprintf(out, size, "%s", initial != NULL ? initial : "");
    field.label = label != NULL ? label : "Texto";
    field.value = out;
    field.capacity = size;
    field.required = false;
    field.hint = NULL;
    return ui_form(title, "", &field, 1, NULL, -1);
}

#ifndef _WIN32
static int ui_read_byte_timeout(int milliseconds)
{
    fd_set set;
    struct timeval timeout;
    unsigned char c;

    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    timeout.tv_sec = milliseconds / 1000;
    timeout.tv_usec = (milliseconds % 1000) * 1000;
    if (select(STDIN_FILENO + 1, &set, NULL, NULL, &timeout) <= 0) {
        return -1;
    }
    if (read(STDIN_FILENO, &c, 1) != 1) {
        return -1;
    }
    return (int)c;
}
#endif

UiEvent ui_read_key(void)
{
    UiEvent event = {UI_KEY_NONE, '\0'};

#ifdef _WIN32
    int c = _getch();
    if (c == 0 || c == 224) {
        int code = _getch();
        switch (code) {
            case 72: event.key = UI_KEY_UP; break;
            case 80: event.key = UI_KEY_DOWN; break;
            case 75: event.key = UI_KEY_LEFT; break;
            case 77: event.key = UI_KEY_RIGHT; break;
            case 71: event.key = UI_KEY_HOME; break;
            case 79: event.key = UI_KEY_END; break;
            case 73: event.key = UI_KEY_PAGE_UP; break;
            case 81: event.key = UI_KEY_PAGE_DOWN; break;
            case 83: event.key = UI_KEY_DELETE; break;
            default: event.key = UI_KEY_NONE; break;
        }
        return event;
    }
    if (c == 3) {
        event.key = UI_KEY_CTRL_C;
    } else if (c == 19) {
        event.key = UI_KEY_CTRL_S;
    } else if (c == 13 || c == 10) {
        event.key = UI_KEY_ENTER;
    } else if (c == 27) {
        event.key = UI_KEY_ESCAPE;
    } else if (c == 9) {
        event.key = UI_KEY_TAB;
    } else if (c == 8 || c == 127) {
        event.key = UI_KEY_BACKSPACE;
    } else if (c >= 32) {
        event.key = UI_KEY_CHAR;
        event.ch = (char)c;
    }
    return event;
#else
    unsigned char c;

    if (read(STDIN_FILENO, &c, 1) != 1) {
        event.key = UI_KEY_CTRL_C;
        return event;
    }
    if (c == 27) {
        int second = ui_read_byte_timeout(60);
        if (second < 0) {
            event.key = UI_KEY_ESCAPE;
            return event;
        }
        if (second == '[' || second == 'O') {
            int third = ui_read_byte_timeout(60);
            switch (third) {
                case 'A': event.key = UI_KEY_UP; break;
                case 'B': event.key = UI_KEY_DOWN; break;
                case 'C': event.key = UI_KEY_RIGHT; break;
                case 'D': event.key = UI_KEY_LEFT; break;
                case 'H': event.key = UI_KEY_HOME; break;
                case 'F': event.key = UI_KEY_END; break;
                case '3': {
                    int fourth = ui_read_byte_timeout(60);
                    event.key = fourth == '~' ? UI_KEY_DELETE : UI_KEY_NONE;
                    break;
                }
                case '5': {
                    int fourth = ui_read_byte_timeout(60);
                    event.key = fourth == '~' ? UI_KEY_PAGE_UP : UI_KEY_NONE;
                    break;
                }
                case '6': {
                    int fourth = ui_read_byte_timeout(60);
                    event.key = fourth == '~' ? UI_KEY_PAGE_DOWN : UI_KEY_NONE;
                    break;
                }
                default:
                    event.key = UI_KEY_NONE;
                    break;
            }
        }
        return event;
    }
    if (c == 3) {
        event.key = UI_KEY_CTRL_C;
    } else if (c == 19) {
        event.key = UI_KEY_CTRL_S;
    } else if (c == '\r' || c == '\n') {
        event.key = UI_KEY_ENTER;
    } else if (c == 9) {
        event.key = UI_KEY_TAB;
    } else if (c == 8 || c == 127) {
        event.key = UI_KEY_BACKSPACE;
    } else if (c >= 32) {
        event.key = UI_KEY_CHAR;
        event.ch = (char)c;
    }
    return event;
#endif
}
