#ifndef BIBLIOTECA_UI_H
#define BIBLIOTECA_UI_H

#include <stdbool.h>
#include <stddef.h>

#define UI_MIN_WIDTH 80
#define UI_MIN_HEIGHT 24
#define UI_MAX_COLUMNS 8

typedef enum {
    UI_COLOR_DEFAULT,
    UI_COLOR_TITLE,
    UI_COLOR_SUCCESS,
    UI_COLOR_ERROR,
    UI_COLOR_WARNING,
    UI_COLOR_SELECTED,
    UI_COLOR_DIM
} UiColor;

typedef enum {
    UI_KEY_NONE,
    UI_KEY_UP,
    UI_KEY_DOWN,
    UI_KEY_LEFT,
    UI_KEY_RIGHT,
    UI_KEY_HOME,
    UI_KEY_END,
    UI_KEY_PAGE_UP,
    UI_KEY_PAGE_DOWN,
    UI_KEY_ENTER,
    UI_KEY_ESCAPE,
    UI_KEY_TAB,
    UI_KEY_BACKSPACE,
    UI_KEY_DELETE,
    UI_KEY_CTRL_C,
    UI_KEY_CTRL_S,
    UI_KEY_CHAR
} UiKey;

typedef struct {
    UiKey key;
    char ch;
} UiEvent;

typedef struct {
    const char *headers[UI_MAX_COLUMNS];
    int widths[UI_MAX_COLUMNS];
    int columns;
} UiTable;

typedef struct {
    const char *label;
    char *value;
    size_t capacity;
    bool required;
    const char *hint;
} UiField;

bool ui_init(char *err, size_t err_size);
void ui_shutdown(void);
int ui_width(void);
int ui_height(void);
bool ui_size_ok(void);
bool ui_wait_size(void);
void ui_clear(void);
void ui_flush(void);
void ui_move(int row, int col);
void ui_set_color(UiColor color);
void ui_reset_color(void);
void ui_draw_text(int row, int col, const char *text);
void ui_draw_textf(int row, int col, const char *fmt, ...);
void ui_draw_hline(int row, int col, int width);
void ui_draw_box(int row, int col, int height, int width, const char *title);
void ui_draw_header(const char *section, const char *status);
void ui_draw_footer(const char *help, const char *status);
void ui_clear_row(int row);
void ui_draw_wrapped(int row, int col, int width, const char *text, int max_lines);

UiEvent ui_read_key(void);
int ui_menu(const char *title, const char *subtitle,
            const char *const *items, size_t count, const char *footer);
void ui_table_header(const UiTable *table, int row, int col, int width);
void ui_table_row(const UiTable *table, int row, int col, int width,
                  const char *const *cells, bool selected);
void ui_table_empty(const char *message, int row, int col, int width);
void ui_message(const char *title, const char *message, bool error);
bool ui_confirm(const char *title, const char *message);
bool ui_prompt_text(const char *title, const char *label,
                    const char *initial, char *out, size_t size);
bool ui_form(const char *title, const char *subtitle,
             UiField *fields, size_t count, const char *error_message,
             int error_field);

#endif
