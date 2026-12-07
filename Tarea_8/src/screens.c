#include "screens.h"

#include "db.h"
#include "dates.h"
#include "json.h"
#include "ui.h"
#include "util.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define APP_STATUS_SIZE 512
#define OPTION_LABEL_SIZE 220

typedef struct {
    Library *library;
    const char *path;
    bool dirty;
    char status[APP_STATUS_SIZE];
} App;

typedef struct {
    int id;
    char label[OPTION_LABEL_SIZE];
} Option;

static const char *app_state_label(const App *app)
{
    return app->dirty ? "Cambios sin guardar" : "Datos guardados";
}

static bool app_save(App *app, bool force)
{
    char err[DB_ERROR_SIZE];

    if (!app->dirty && !force) {
        snprintf(app->status, sizeof(app->status), "Datos guardados.");
        return true;
    }
    if (json_save_library(app->library, app->path, err, sizeof(err))) {
        app->dirty = false;
        snprintf(app->status, sizeof(app->status), "Datos guardados.");
        return true;
    }
    snprintf(app->status, sizeof(app->status), "No se pudo guardar: %s", err);
    return false;
}

static void app_after_mutation(App *app, const char *success_message)
{
    app->dirty = true;
    if (app_save(app, false)) {
        ui_message("Operacion completada", success_message, false);
    } else {
        ui_message("Cambio sin guardar", app->status, true);
    }
}

static bool key_is(UiEvent event, char expected)
{
    return event.key == UI_KEY_CHAR &&
           tolower((unsigned char)event.ch) ==
               tolower((unsigned char)expected);
}

static void copy_text(char *destination, size_t size, const char *source,
                      size_t max_chars)
{
    utf8_copy(destination, size, source, max_chars);
}

static int book_error_field(const char *error)
{
    if (str_contains_fold(error, "titulo")) {
        return 0;
    }
    if (str_contains_fold(error, "autor")) {
        return 1;
    }
    if (str_contains_fold(error, "isbn")) {
        return 2;
    }
    if (str_contains_fold(error, "categoria")) {
        return 3;
    }
    if (str_contains_fold(error, "anio")) {
        return 4;
    }
    if (str_contains_fold(error, "ejemplar")) {
        return 5;
    }
    return -1;
}

static int student_error_field(const char *error)
{
    if (str_contains_fold(error, "matricula")) {
        return 0;
    }
    if (str_contains_fold(error, "nombre")) {
        return 1;
    }
    if (str_contains_fold(error, "apellido")) {
        return 2;
    }
    if (str_contains_fold(error, "carrera")) {
        return 3;
    }
    if (str_contains_fold(error, "correo")) {
        return 4;
    }
    if (str_contains_fold(error, "telefono")) {
        return 5;
    }
    return -1;
}

static int employee_error_field(const char *error)
{
    if (str_contains_fold(error, "codigo")) {
        return 0;
    }
    if (str_contains_fold(error, "nombre")) {
        return 1;
    }
    if (str_contains_fold(error, "apellido")) {
        return 2;
    }
    if (str_contains_fold(error, "cargo")) {
        return 3;
    }
    if (str_contains_fold(error, "correo")) {
        return 4;
    }
    if (str_contains_fold(error, "telefono")) {
        return 5;
    }
    return -1;
}

static void show_detail(const char *section, const char *title,
                        const char *const *lines, size_t count)
{
    for (;;) {
        UiEvent event;
        int box_width;
        int box_height;
        int box_row;
        int box_col;
        size_t i;

        if (!ui_wait_size()) {
            return;
        }
        box_width = ui_width() - 8;
        if (box_width > 76) {
            box_width = 76;
        }
        box_height = (int)count + 4;
        if (box_height > ui_height() - 6) {
            box_height = ui_height() - 6;
        }
        if (box_height < 5) {
            box_height = 5;
        }
        box_row = (ui_height() - box_height) / 2 + 1;
        box_col = (ui_width() - box_width) / 2 + 1;
        ui_clear();
        ui_draw_header(section, NULL);
        ui_draw_box(box_row, box_col, box_height, box_width, title);
        for (i = 0; i < count && i + 3 < (size_t)box_height; i++) {
            char buffer[512];
            utf8_copy(buffer, sizeof(buffer), lines[i], (size_t)(box_width - 6));
            ui_draw_text(box_row + 2 + (int)i, box_col + 3, buffer);
        }
        ui_draw_footer("Enter o Esc para volver", NULL);
        ui_flush();
        event = ui_read_key();
        if (event.key == UI_KEY_ENTER || event.key == UI_KEY_ESCAPE ||
            event.key == UI_KEY_CTRL_C) {
            return;
        }
    }
}

static int select_option(const char *title, Option *options, size_t count)
{
    char search[128] = "";

    for (;;) {
        const char **labels;
        size_t *visible;
        size_t visible_count = 0;
        size_t i;
        int choice;
        int result = -1;

        labels = xmalloc((count + 1) * sizeof(char *));
        visible = xmalloc((count + 1) * sizeof(size_t));
        labels[visible_count++] = "Buscar...";
        for (i = 0; i < count; i++) {
            if (search[0] == '\0' ||
                str_contains_fold(options[i].label, search)) {
                labels[visible_count] = options[i].label;
                visible[visible_count - 1] = i;
                visible_count++;
            }
        }
        choice = ui_menu(title, search[0] != '\0' ? search : "Selecciona un registro",
                         labels, visible_count,
                         "Enter: seleccionar   Esc: cancelar");
        if (choice > 0) {
            result = options[visible[choice - 1]].id;
        }
        xfree(labels);
        xfree(visible);
        if (choice < 0) {
            return -1;
        }
        if (choice == 0) {
            char text[128];
            copy_text(text, sizeof(text), search, sizeof(search));
            if (ui_prompt_text("Buscar", "Texto a buscar", search, text,
                               sizeof(text))) {
                copy_text(search, sizeof(search), text, sizeof(search));
            }
            continue;
        }
        return result;
    }
}

static Option *book_options(const Library *library, size_t *out_count,
                            bool only_available)
{
    Option *options = xmalloc((library->book_count + 1) * sizeof(Option));
    size_t count = 0;
    size_t i;

    for (i = 0; i < library->book_count; i++) {
        const Book *book = &library->books[i];
        if (!book->active || (only_available && book->available_copies <= 0)) {
            continue;
        }
        options[count].id = book->id;
        snprintf(options[count].label, sizeof(options[count].label),
                 "#%d %s - %s (%d disp.)", book->id, book->title,
                 book->author, book->available_copies);
        count++;
    }
    *out_count = count;
    return options;
}

static Option *student_options(const Library *library, size_t *out_count)
{
    Option *options = xmalloc((library->student_count + 1) * sizeof(Option));
    size_t count = 0;
    size_t i;

    for (i = 0; i < library->student_count; i++) {
        const Student *student = &library->students[i];
        if (!student->active) {
            continue;
        }
        options[count].id = student->id;
        snprintf(options[count].label, sizeof(options[count].label),
                 "#%d %s %s - %s", student->id, student->first_name,
                 student->last_name, student->matricula);
        count++;
    }
    *out_count = count;
    return options;
}

static Option *employee_options(const Library *library, size_t *out_count)
{
    Option *options = xmalloc((library->employee_count + 1) * sizeof(Option));
    size_t count = 0;
    size_t i;

    for (i = 0; i < library->employee_count; i++) {
        const Employee *employee = &library->employees[i];
        if (!employee->active) {
            continue;
        }
        options[count].id = employee->id;
        snprintf(options[count].label, sizeof(options[count].label),
                 "#%d %s %s - %s", employee->id, employee->first_name,
                 employee->last_name, employee->code);
        count++;
    }
    *out_count = count;
    return options;
}

static bool book_matches(const Book *book, const char *search)
{
    if (search == NULL || search[0] == '\0') {
        return true;
    }
    return str_contains_fold(book->title, search) ||
           str_contains_fold(book->author, search) ||
           str_contains_fold(book->isbn, search) ||
           str_contains_fold(book->category, search);
}

static bool student_matches(const Student *student, const char *search)
{
    if (search == NULL || search[0] == '\0') {
        return true;
    }
    return str_contains_fold(student->matricula, search) ||
           str_contains_fold(student->first_name, search) ||
           str_contains_fold(student->last_name, search) ||
           str_contains_fold(student->career, search);
}

static bool employee_matches(const Employee *employee, const char *search)
{
    if (search == NULL || search[0] == '\0') {
        return true;
    }
    return str_contains_fold(employee->code, search) ||
           str_contains_fold(employee->first_name, search) ||
           str_contains_fold(employee->last_name, search) ||
           str_contains_fold(employee->position, search);
}

static void book_detail(const Library *library, const Book *book)
{
    char lines[14][200];
    const char *pointers[14];
    size_t count = 0;
    size_t i;
    char status[32];

    snprintf(lines[count], sizeof(lines[count]), "ID: %d", book->id);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Titulo: %s", book->title);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Autor: %s", book->author);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "ISBN: %s", book->isbn);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Categoria: %s", book->category);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]),
             "Anio: %d   Ejemplares: %d   Disponibles: %d", book->year,
             book->total_copies, book->available_copies);
    pointers[count] = lines[count];
    count++;
    snprintf(status, sizeof(status), "%s", book->active ? "Activo" : "Inactivo");
    snprintf(lines[count], sizeof(lines[count]),
             "Estado: %s   Prestamos activos: %d   Historicos: %d", status,
             db_active_loans_for_book(library, book->id),
             db_loans_for_book(library, book->id));
    pointers[count] = lines[count];
    count++;
    for (i = 0; i < library->loan_count && count < 14; i++) {
        const Loan *loan = &library->loans[i];
        char loan_date[11];
        char due_date[11];
        char return_date[11];
        const Student *student;

        if (loan->book_id != book->id) {
            continue;
        }
        date_format(loan->loan_date, loan_date);
        date_format(loan->due_date, due_date);
        student = db_find_student_const(library, loan->student_id);
        if (loan->returned) {
            date_format(loan->return_date, return_date);
            snprintf(lines[count], sizeof(lines[count]),
                     "#%d %s: %s -> %s, devuelto %s", loan->id,
                     student != NULL ? student->first_name : "?",
                     loan_date, due_date, return_date);
        } else {
            snprintf(lines[count], sizeof(lines[count]),
                     "#%d %s: %s -> %s (%s, %d dias)", loan->id,
                     student != NULL ? student->first_name : "?",
                     loan_date, due_date,
                     db_loan_status_label(db_loan_status(loan)),
                     db_loan_late_days(loan));
        }
        pointers[count] = lines[count];
        count++;
    }
    if (db_loans_for_book(library, book->id) == 0) {
        snprintf(lines[count], sizeof(lines[count]), "Sin prestamos registrados.");
        pointers[count] = lines[count];
        count++;
    }
    show_detail("Libros", book->title, pointers, count);
}

static void book_form(App *app, const Book *book)
{
    char title[BOOK_TITLE_MAX + 1];
    char author[BOOK_AUTHOR_MAX + 1];
    char isbn[BOOK_ISBN_MAX + 1];
    char category[BOOK_CATEGORY_MAX + 1];
    char year_text[16];
    char copies_text[16];
    char error[DB_ERROR_SIZE] = "";
    UiField fields[6];

    if (book != NULL) {
        copy_text(title, sizeof(title), book->title, BOOK_TITLE_MAX);
        copy_text(author, sizeof(author), book->author, BOOK_AUTHOR_MAX);
        copy_text(isbn, sizeof(isbn), book->isbn, BOOK_ISBN_MAX);
        copy_text(category, sizeof(category), book->category, BOOK_CATEGORY_MAX);
        snprintf(year_text, sizeof(year_text), "%d", book->year);
        snprintf(copies_text, sizeof(copies_text), "%d", book->total_copies);
    } else {
        title[0] = '\0';
        author[0] = '\0';
        isbn[0] = '\0';
        category[0] = '\0';
        snprintf(year_text, sizeof(year_text), "%d", date_current_year());
        snprintf(copies_text, sizeof(copies_text), "1");
    }
    fields[0] = (UiField){"Titulo", title, sizeof(title), true, NULL};
    fields[1] = (UiField){"Autor", author, sizeof(author), true, NULL};
    fields[2] = (UiField){"ISBN", isbn, sizeof(isbn), false, NULL};
    fields[3] = (UiField){"Categoria", category, sizeof(category), false, NULL};
    fields[4] = (UiField){"Anio", year_text, sizeof(year_text), true, NULL};
    fields[5] = (UiField){"Ejemplares", copies_text, sizeof(copies_text), true, NULL};

    {
        int error_field = -1;

        for (;;) {
            int year;
            int copies;
            bool ok;
            int id = 0;
            BookInput input;

            if (!ui_form(book != NULL ? "Editar libro" : "Nuevo libro",
                         book != NULL ? book->title
                                      : "Completa los datos del libro",
                         fields, 6, error, error_field)) {
                return;
            }
            error[0] = '\0';
            error_field = -1;
            if (!parse_int(year_text, &year)) {
                snprintf(error, sizeof(error),
                         "El anio debe ser un numero entero.");
                error_field = 4;
                continue;
            }
            if (!parse_int(copies_text, &copies)) {
                snprintf(error, sizeof(error),
                         "Los ejemplares deben ser un numero entero.");
                error_field = 5;
                continue;
            }
            input = (BookInput){title, author, isbn, category, year, copies};
            if (book != NULL) {
                ok = db_update_book(app->library, book->id, &input, error,
                                    sizeof(error));
            } else {
                ok = db_add_book(app->library, &input, &id, error,
                                 sizeof(error));
            }
            if (!ok) {
                error_field = book_error_field(error);
                continue;
            }
            app_after_mutation(app,
                               book != NULL
                                   ? "El libro se actualizo correctamente."
                                   : "El libro se registro correctamente.");
            return;
        }
    }
}

static void books_screen(App *app)
{
    size_t selected = 0;
    size_t scroll = 0;
    char search[128] = "";
    size_t *indices = NULL;
    size_t capacity = 0;
    const UiTable table = {
        {"ID", "Titulo", "Autor", "Anio", "Ejempl.", "Disp."},
        {4, 26, 20, 6, 7, 7},
        6
    };

    for (;;) {
        size_t count = 0;
        size_t i;
        int visible;
        UiEvent event;

        if (!ui_wait_size()) {
            xfree(indices);
            return;
        }
        if (app->library->book_count > capacity) {
            capacity = app->library->book_count;
            indices = xrealloc(indices, capacity * sizeof(size_t));
        }
        for (i = 0; i < app->library->book_count; i++) {
            const Book *book = &app->library->books[i];
            if (book->active && book_matches(book, search)) {
                indices[count++] = i;
            }
        }
        visible = ui_height() - 9;
        if (visible < 1) {
            visible = 1;
        }
        if (count == 0) {
            selected = 0;
            scroll = 0;
        } else {
            if (selected >= count) {
                selected = count - 1;
            }
            if (selected < scroll) {
                scroll = selected;
            }
            if (selected >= scroll + (size_t)visible) {
                scroll = selected - (size_t)visible + 1;
            }
        }

        ui_clear();
        ui_draw_header("Libros", app_state_label(app));
        {
            unsigned long first = count == 0 ? 0 : (unsigned long)(scroll + 1);
            unsigned long last =
                count == 0
                    ? 0
                    : (unsigned long)(scroll + (size_t)visible > count
                                          ? count
                                          : scroll + (size_t)visible);
            if (search[0] != '\0') {
                ui_draw_textf(4, 2, "Buscar: %s   Mostrando %lu-%lu de %lu",
                              search, first, last, (unsigned long)count);
            } else {
                ui_draw_textf(4, 2,
                              "Libros activos: %lu   Mostrando %lu-%lu",
                              (unsigned long)count, first, last);
            }
        }
        ui_table_header(&table, 5, 2, 75);
        if (count == 0) {
            ui_table_empty(search[0] != '\0'
                               ? "No se encontraron libros con ese texto."
                               : "No hay libros activos registrados.",
                           8, 2, 75);
        } else {
            for (i = 0; i < (size_t)visible && scroll + i < count; i++) {
                const Book *book = &app->library->books[indices[scroll + i]];
                char id_text[16];
                char year_text[16];
                char copies_text[16];
                char available_text[16];
                const char *cells[6];

                snprintf(id_text, sizeof(id_text), "%d", book->id);
                snprintf(year_text, sizeof(year_text), "%d", book->year);
                snprintf(copies_text, sizeof(copies_text), "%d",
                         book->total_copies);
                snprintf(available_text, sizeof(available_text), "%d",
                         book->available_copies);
                cells[0] = id_text;
                cells[1] = book->title;
                cells[2] = book->author;
                cells[3] = year_text;
                cells[4] = copies_text;
                cells[5] = available_text;
                ui_table_row(&table, 8 + (int)i, 2, 75, cells,
                             scroll + i == selected);
            }
        }
        ui_draw_footer("A: alta   E: editar   B: baja   /: buscar   Enter: detalle   Esc: volver",
                       NULL);
        ui_flush();

        event = ui_read_key();
        if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
            xfree(indices);
            return;
        }
        if (key_is(event, '/')) {
            char query[128];
            copy_text(query, sizeof(query), search, sizeof(search));
            if (ui_prompt_text("Buscar libros", "Texto a buscar", search, query,
                               sizeof(query))) {
                copy_text(search, sizeof(search), query, sizeof(search));
                selected = 0;
                scroll = 0;
            }
            continue;
        }
        if (key_is(event, 'a')) {
            book_form(app, NULL);
            continue;
        }
        if (key_is(event, 'e')) {
            if (count == 0) {
                ui_message("Sin seleccion", "No hay un libro activo para editar.",
                           true);
            } else {
                book_form(app, &app->library->books[indices[selected]]);
            }
            continue;
        }
        if (key_is(event, 'b')) {
            if (count == 0) {
                ui_message("Sin seleccion", "No hay un libro activo para dar de baja.",
                           true);
            } else {
                const Book *book = &app->library->books[indices[selected]];
                char message[256];
                char err[DB_ERROR_SIZE];
                snprintf(message, sizeof(message),
                         "Se dara de baja el libro #%d '%s'. Conserva su historial. Continuar?",
                         book->id, book->title);
                if (ui_confirm("Dar de baja libro", message)) {
                    if (db_deactivate_book(app->library, book->id, err,
                                           sizeof(err))) {
                        app_after_mutation(app,
                                           "El libro quedo inactivo y conserva su historial.");
                    } else {
                        ui_message("No se puede dar de baja", err, true);
                    }
                }
            }
            continue;
        }
        if (event.key == UI_KEY_ENTER) {
            if (count == 0) {
                ui_message("Sin seleccion", "No hay un libro para mostrar.", true);
            } else {
                book_detail(app->library,
                            &app->library->books[indices[selected]]);
            }
            continue;
        }
        if (event.key == UI_KEY_UP) {
            if (count > 0) {
                selected = selected == 0 ? count - 1 : selected - 1;
            }
        } else if (event.key == UI_KEY_DOWN) {
            if (count > 0) {
                selected = (selected + 1) % count;
            }
        } else if (event.key == UI_KEY_HOME) {
            selected = 0;
        } else if (event.key == UI_KEY_END && count > 0) {
            selected = count - 1;
        } else if (event.key == UI_KEY_PAGE_UP && count > 0) {
            selected = selected > (size_t)visible ? selected - (size_t)visible : 0;
        } else if (event.key == UI_KEY_PAGE_DOWN && count > 0) {
            selected += (size_t)visible;
            if (selected >= count) {
                selected = count - 1;
            }
        }
    }
}

static void student_detail(const Library *library, const Student *student)
{
    char lines[14][200];
    const char *pointers[14];
    size_t count = 0;
    size_t i;

    snprintf(lines[count], sizeof(lines[count]), "ID: %d", student->id);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Matricula: %s",
             student->matricula);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Nombre: %s %s",
             student->first_name, student->last_name);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Carrera: %s", student->career);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Correo: %s   Telefono: %s",
             student->email, student->phone);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]),
             "Estado: %s   Prestamos activos: %d   Historicos: %d",
             student->active ? "Activo" : "Inactivo",
             db_active_loans_for_student(library, student->id),
             db_loans_for_student(library, student->id));
    pointers[count] = lines[count];
    count++;
    for (i = 0; i < library->loan_count && count < 14; i++) {
        const Loan *loan = &library->loans[i];
        char loan_date[11];
        char due_date[11];
        char return_date[11];
        const Book *book;

        if (loan->student_id != student->id) {
            continue;
        }
        date_format(loan->loan_date, loan_date);
        date_format(loan->due_date, due_date);
        book = db_find_book_const(library, loan->book_id);
        if (loan->returned) {
            date_format(loan->return_date, return_date);
            snprintf(lines[count], sizeof(lines[count]),
                     "#%d %s: %s -> %s, devuelto %s", loan->id,
                     book != NULL ? book->title : "?", loan_date, due_date,
                     return_date);
        } else {
            snprintf(lines[count], sizeof(lines[count]),
                     "#%d %s: %s -> %s (%s)", loan->id,
                     book != NULL ? book->title : "?", loan_date, due_date,
                     db_loan_status_label(db_loan_status(loan)));
        }
        pointers[count] = lines[count];
        count++;
    }
    if (db_loans_for_student(library, student->id) == 0) {
        snprintf(lines[count], sizeof(lines[count]), "Sin prestamos registrados.");
        pointers[count] = lines[count];
        count++;
    }
    show_detail("Estudiantes", student->first_name, pointers, count);
}

static void student_form(App *app, const Student *student)
{
    char matricula[STUDENT_MATRICULA_MAX + 1];
    char first_name[PERSON_NAME_MAX + 1];
    char last_name[PERSON_NAME_MAX + 1];
    char career[STUDENT_CAREER_MAX + 1];
    char email[EMAIL_MAX + 1];
    char phone[PHONE_MAX + 1];
    char error[DB_ERROR_SIZE] = "";
    UiField fields[6];

    if (student != NULL) {
        copy_text(matricula, sizeof(matricula), student->matricula,
                  STUDENT_MATRICULA_MAX);
        copy_text(first_name, sizeof(first_name), student->first_name,
                  PERSON_NAME_MAX);
        copy_text(last_name, sizeof(last_name), student->last_name,
                  PERSON_NAME_MAX);
        copy_text(career, sizeof(career), student->career,
                  STUDENT_CAREER_MAX);
        copy_text(email, sizeof(email), student->email, EMAIL_MAX);
        copy_text(phone, sizeof(phone), student->phone, PHONE_MAX);
    } else {
        matricula[0] = '\0';
        first_name[0] = '\0';
        last_name[0] = '\0';
        career[0] = '\0';
        email[0] = '\0';
        phone[0] = '\0';
    }
    fields[0] = (UiField){"Matricula", matricula, sizeof(matricula), true, NULL};
    fields[1] = (UiField){"Nombre", first_name, sizeof(first_name), true, NULL};
    fields[2] = (UiField){"Apellido", last_name, sizeof(last_name), true, NULL};
    fields[3] = (UiField){"Carrera", career, sizeof(career), true, NULL};
    fields[4] = (UiField){"Correo", email, sizeof(email), false, NULL};
    fields[5] = (UiField){"Telefono", phone, sizeof(phone), false, NULL};

    {
        int error_field = -1;

        for (;;) {
            bool ok;
            int id = 0;
            StudentInput input;

            if (!ui_form(student != NULL ? "Editar estudiante"
                                         : "Nuevo estudiante",
                         student != NULL
                             ? student->first_name
                             : "Completa los datos del estudiante",
                         fields, 6, error, error_field)) {
                return;
            }
            error[0] = '\0';
            error_field = -1;
            input = (StudentInput){matricula, first_name, last_name, career,
                                   email, phone};
            if (student != NULL) {
                ok = db_update_student(app->library, student->id, &input,
                                       error, sizeof(error));
            } else {
                ok = db_add_student(app->library, &input, &id, error,
                                    sizeof(error));
            }
            if (!ok) {
                error_field = student_error_field(error);
                continue;
            }
            app_after_mutation(app,
                               student != NULL
                                   ? "El estudiante se actualizo correctamente."
                                   : "El estudiante se registro correctamente.");
            return;
        }
    }
}

static void students_screen(App *app)
{
    size_t selected = 0;
    size_t scroll = 0;
    char search[128] = "";
    size_t *indices = NULL;
    size_t capacity = 0;
    const UiTable table = {
        {"ID", "Matricula", "Nombre", "Apellido", "Carrera", "Activos"},
        {4, 12, 17, 17, 13, 7},
        6
    };

    for (;;) {
        size_t count = 0;
        size_t i;
        int visible;
        UiEvent event;

        if (!ui_wait_size()) {
            xfree(indices);
            return;
        }
        if (app->library->student_count > capacity) {
            capacity = app->library->student_count;
            indices = xrealloc(indices, capacity * sizeof(size_t));
        }
        for (i = 0; i < app->library->student_count; i++) {
            const Student *student = &app->library->students[i];
            if (student->active && student_matches(student, search)) {
                indices[count++] = i;
            }
        }
        visible = ui_height() - 9;
        if (visible < 1) {
            visible = 1;
        }
        if (count == 0) {
            selected = 0;
            scroll = 0;
        } else {
            if (selected >= count) {
                selected = count - 1;
            }
            if (selected < scroll) {
                scroll = selected;
            }
            if (selected >= scroll + (size_t)visible) {
                scroll = selected - (size_t)visible + 1;
            }
        }

        ui_clear();
        ui_draw_header("Estudiantes", app_state_label(app));
        {
            unsigned long first = count == 0 ? 0 : (unsigned long)(scroll + 1);
            unsigned long last =
                count == 0
                    ? 0
                    : (unsigned long)(scroll + (size_t)visible > count
                                          ? count
                                          : scroll + (size_t)visible);
            if (search[0] != '\0') {
                ui_draw_textf(4, 2, "Buscar: %s   Mostrando %lu-%lu de %lu",
                              search, first, last, (unsigned long)count);
            } else {
                ui_draw_textf(4, 2,
                              "Estudiantes activos: %lu   Mostrando %lu-%lu",
                              (unsigned long)count, first, last);
            }
        }
        ui_table_header(&table, 5, 2, 75);
        if (count == 0) {
            ui_table_empty(search[0] != '\0'
                               ? "No se encontraron estudiantes con ese texto."
                               : "No hay estudiantes activos registrados.",
                           8, 2, 75);
        } else {
            for (i = 0; i < (size_t)visible && scroll + i < count; i++) {
                const Student *student =
                    &app->library->students[indices[scroll + i]];
                char id_text[16];
                char active_text[16];
                const char *cells[6];

                snprintf(id_text, sizeof(id_text), "%d", student->id);
                snprintf(active_text, sizeof(active_text), "%d",
                         db_active_loans_for_student(app->library,
                                                     student->id));
                cells[0] = id_text;
                cells[1] = student->matricula;
                cells[2] = student->first_name;
                cells[3] = student->last_name;
                cells[4] = student->career;
                cells[5] = active_text;
                ui_table_row(&table, 8 + (int)i, 2, 75, cells,
                             scroll + i == selected);
            }
        }
        ui_draw_footer("A: alta   E: editar   B: baja   /: buscar   Enter: detalle   Esc: volver",
                       NULL);
        ui_flush();

        event = ui_read_key();
        if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
            xfree(indices);
            return;
        }
        if (key_is(event, '/')) {
            char query[128];
            copy_text(query, sizeof(query), search, sizeof(search));
            if (ui_prompt_text("Buscar estudiantes", "Texto a buscar", search,
                               query, sizeof(query))) {
                copy_text(search, sizeof(search), query, sizeof(search));
                selected = 0;
                scroll = 0;
            }
            continue;
        }
        if (key_is(event, 'a')) {
            student_form(app, NULL);
            continue;
        }
        if (key_is(event, 'e')) {
            if (count == 0) {
                ui_message("Sin seleccion",
                           "No hay un estudiante activo para editar.", true);
            } else {
                student_form(app,
                             &app->library->students[indices[selected]]);
            }
            continue;
        }
        if (key_is(event, 'b')) {
            if (count == 0) {
                ui_message("Sin seleccion",
                           "No hay un estudiante activo para dar de baja.", true);
            } else {
                const Student *student =
                    &app->library->students[indices[selected]];
                char message[256];
                char err[DB_ERROR_SIZE];
                snprintf(message, sizeof(message),
                         "Se dara de baja al estudiante #%d %s %s. Conserva su historial. Continuar?",
                         student->id, student->first_name, student->last_name);
                if (ui_confirm("Dar de baja estudiante", message)) {
                    if (db_deactivate_student(app->library, student->id, err,
                                              sizeof(err))) {
                        app_after_mutation(app,
                                           "El estudiante quedo inactivo y conserva su historial.");
                    } else {
                        ui_message("No se puede dar de baja", err, true);
                    }
                }
            }
            continue;
        }
        if (event.key == UI_KEY_ENTER) {
            if (count == 0) {
                ui_message("Sin seleccion", "No hay un estudiante para mostrar.",
                           true);
            } else {
                student_detail(app->library,
                               &app->library->students[indices[selected]]);
            }
            continue;
        }
        if (event.key == UI_KEY_UP) {
            if (count > 0) {
                selected = selected == 0 ? count - 1 : selected - 1;
            }
        } else if (event.key == UI_KEY_DOWN) {
            if (count > 0) {
                selected = (selected + 1) % count;
            }
        } else if (event.key == UI_KEY_HOME) {
            selected = 0;
        } else if (event.key == UI_KEY_END && count > 0) {
            selected = count - 1;
        } else if (event.key == UI_KEY_PAGE_UP && count > 0) {
            selected = selected > (size_t)visible ? selected - (size_t)visible : 0;
        } else if (event.key == UI_KEY_PAGE_DOWN && count > 0) {
            selected += (size_t)visible;
            if (selected >= count) {
                selected = count - 1;
            }
        }
    }
}

static void employee_detail(const Library *library, const Employee *employee)
{
    char lines[14][200];
    const char *pointers[14];
    size_t count = 0;
    size_t i;

    snprintf(lines[count], sizeof(lines[count]), "ID: %d", employee->id);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Codigo: %s", employee->code);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Nombre: %s %s",
             employee->first_name, employee->last_name);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Cargo: %s",
             employee->position);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Correo: %s   Telefono: %s",
             employee->email, employee->phone);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]),
             "Estado: %s   Prestamos activos: %d   Historicos: %d",
             employee->active ? "Activo" : "Inactivo",
             db_active_loans_for_employee(library, employee->id),
             db_loans_for_employee(library, employee->id));
    pointers[count] = lines[count];
    count++;
    for (i = 0; i < library->loan_count && count < 14; i++) {
        const Loan *loan = &library->loans[i];
        char loan_date[11];
        char due_date[11];
        char return_date[11];
        const Book *book;
        const Student *student;

        if (loan->employee_id != employee->id) {
            continue;
        }
        date_format(loan->loan_date, loan_date);
        date_format(loan->due_date, due_date);
        book = db_find_book_const(library, loan->book_id);
        student = db_find_student_const(library, loan->student_id);
        if (loan->returned) {
            date_format(loan->return_date, return_date);
            snprintf(lines[count], sizeof(lines[count]),
                     "#%d %s -> %s (%s %s), devuelto %s", loan->id,
                     book != NULL ? book->title : "?",
                     student != NULL ? student->first_name : "?", loan_date,
                     due_date, return_date);
        } else {
            snprintf(lines[count], sizeof(lines[count]),
                     "#%d %s -> %s (%s %s, %s)", loan->id,
                     book != NULL ? book->title : "?",
                     student != NULL ? student->first_name : "?", loan_date,
                     due_date, db_loan_status_label(db_loan_status(loan)));
        }
        pointers[count] = lines[count];
        count++;
    }
    if (db_loans_for_employee(library, employee->id) == 0) {
        snprintf(lines[count], sizeof(lines[count]), "Sin prestamos registrados.");
        pointers[count] = lines[count];
        count++;
    }
    show_detail("Empleados", employee->first_name, pointers, count);
}

static void employee_form(App *app, const Employee *employee)
{
    char code[EMPLOYEE_CODE_MAX + 1];
    char first_name[PERSON_NAME_MAX + 1];
    char last_name[PERSON_NAME_MAX + 1];
    char position[EMPLOYEE_POSITION_MAX + 1];
    char email[EMAIL_MAX + 1];
    char phone[PHONE_MAX + 1];
    char error[DB_ERROR_SIZE] = "";
    UiField fields[6];

    if (employee != NULL) {
        copy_text(code, sizeof(code), employee->code, EMPLOYEE_CODE_MAX);
        copy_text(first_name, sizeof(first_name), employee->first_name,
                  PERSON_NAME_MAX);
        copy_text(last_name, sizeof(last_name), employee->last_name,
                  PERSON_NAME_MAX);
        copy_text(position, sizeof(position), employee->position,
                  EMPLOYEE_POSITION_MAX);
        copy_text(email, sizeof(email), employee->email, EMAIL_MAX);
        copy_text(phone, sizeof(phone), employee->phone, PHONE_MAX);
    } else {
        code[0] = '\0';
        first_name[0] = '\0';
        last_name[0] = '\0';
        position[0] = '\0';
        email[0] = '\0';
        phone[0] = '\0';
    }
    fields[0] = (UiField){"Codigo", code, sizeof(code), true, NULL};
    fields[1] = (UiField){"Nombre", first_name, sizeof(first_name), true, NULL};
    fields[2] = (UiField){"Apellido", last_name, sizeof(last_name), true, NULL};
    fields[3] = (UiField){"Cargo", position, sizeof(position), true, NULL};
    fields[4] = (UiField){"Correo", email, sizeof(email), false, NULL};
    fields[5] = (UiField){"Telefono", phone, sizeof(phone), false, NULL};

    {
        int error_field = -1;

        for (;;) {
            bool ok;
            int id = 0;
            EmployeeInput input;

            if (!ui_form(employee != NULL ? "Editar empleado"
                                          : "Nuevo empleado",
                         employee != NULL
                             ? employee->first_name
                             : "Completa los datos del empleado",
                         fields, 6, error, error_field)) {
                return;
            }
            error[0] = '\0';
            error_field = -1;
            input = (EmployeeInput){code, first_name, last_name, position,
                                    email, phone};
            if (employee != NULL) {
                ok = db_update_employee(app->library, employee->id, &input,
                                        error, sizeof(error));
            } else {
                ok = db_add_employee(app->library, &input, &id, error,
                                     sizeof(error));
            }
            if (!ok) {
                error_field = employee_error_field(error);
                continue;
            }
            app_after_mutation(app,
                               employee != NULL
                                   ? "El empleado se actualizo correctamente."
                                   : "El empleado se registro correctamente.");
            return;
        }
    }
}

static void employees_screen(App *app)
{
    size_t selected = 0;
    size_t scroll = 0;
    char search[128] = "";
    size_t *indices = NULL;
    size_t capacity = 0;
    const UiTable table = {
        {"ID", "Codigo", "Nombre", "Apellido", "Cargo", "Activos"},
        {4, 12, 17, 17, 13, 7},
        6
    };

    for (;;) {
        size_t count = 0;
        size_t i;
        int visible;
        UiEvent event;

        if (!ui_wait_size()) {
            xfree(indices);
            return;
        }
        if (app->library->employee_count > capacity) {
            capacity = app->library->employee_count;
            indices = xrealloc(indices, capacity * sizeof(size_t));
        }
        for (i = 0; i < app->library->employee_count; i++) {
            const Employee *employee = &app->library->employees[i];
            if (employee->active && employee_matches(employee, search)) {
                indices[count++] = i;
            }
        }
        visible = ui_height() - 9;
        if (visible < 1) {
            visible = 1;
        }
        if (count == 0) {
            selected = 0;
            scroll = 0;
        } else {
            if (selected >= count) {
                selected = count - 1;
            }
            if (selected < scroll) {
                scroll = selected;
            }
            if (selected >= scroll + (size_t)visible) {
                scroll = selected - (size_t)visible + 1;
            }
        }

        ui_clear();
        ui_draw_header("Empleados", app_state_label(app));
        {
            unsigned long first = count == 0 ? 0 : (unsigned long)(scroll + 1);
            unsigned long last =
                count == 0
                    ? 0
                    : (unsigned long)(scroll + (size_t)visible > count
                                          ? count
                                          : scroll + (size_t)visible);
            if (search[0] != '\0') {
                ui_draw_textf(4, 2, "Buscar: %s   Mostrando %lu-%lu de %lu",
                              search, first, last, (unsigned long)count);
            } else {
                ui_draw_textf(4, 2,
                              "Empleados activos: %lu   Mostrando %lu-%lu",
                              (unsigned long)count, first, last);
            }
        }
        ui_table_header(&table, 5, 2, 75);
        if (count == 0) {
            ui_table_empty(search[0] != '\0'
                               ? "No se encontraron empleados con ese texto."
                               : "No hay empleados activos registrados.",
                           8, 2, 75);
        } else {
            for (i = 0; i < (size_t)visible && scroll + i < count; i++) {
                const Employee *employee =
                    &app->library->employees[indices[scroll + i]];
                char id_text[16];
                char active_text[16];
                const char *cells[6];

                snprintf(id_text, sizeof(id_text), "%d", employee->id);
                snprintf(active_text, sizeof(active_text), "%d",
                         db_active_loans_for_employee(app->library,
                                                      employee->id));
                cells[0] = id_text;
                cells[1] = employee->code;
                cells[2] = employee->first_name;
                cells[3] = employee->last_name;
                cells[4] = employee->position;
                cells[5] = active_text;
                ui_table_row(&table, 8 + (int)i, 2, 75, cells,
                             scroll + i == selected);
            }
        }
        ui_draw_footer("A: alta   E: editar   B: baja   /: buscar   Enter: detalle   Esc: volver",
                       NULL);
        ui_flush();

        event = ui_read_key();
        if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
            xfree(indices);
            return;
        }
        if (key_is(event, '/')) {
            char query[128];
            copy_text(query, sizeof(query), search, sizeof(search));
            if (ui_prompt_text("Buscar empleados", "Texto a buscar", search,
                               query, sizeof(query))) {
                copy_text(search, sizeof(search), query, sizeof(search));
                selected = 0;
                scroll = 0;
            }
            continue;
        }
        if (key_is(event, 'a')) {
            employee_form(app, NULL);
            continue;
        }
        if (key_is(event, 'e')) {
            if (count == 0) {
                ui_message("Sin seleccion",
                           "No hay un empleado activo para editar.", true);
            } else {
                employee_form(app,
                              &app->library->employees[indices[selected]]);
            }
            continue;
        }
        if (key_is(event, 'b')) {
            if (count == 0) {
                ui_message("Sin seleccion",
                           "No hay un empleado activo para dar de baja.", true);
            } else {
                const Employee *employee =
                    &app->library->employees[indices[selected]];
                char message[256];
                char err[DB_ERROR_SIZE];
                snprintf(message, sizeof(message),
                         "Se dara de baja al empleado #%d %s %s. Su historial se conserva. Continuar?",
                         employee->id, employee->first_name,
                         employee->last_name);
                if (ui_confirm("Dar de baja empleado", message)) {
                    if (db_deactivate_employee(app->library, employee->id, err,
                                               sizeof(err))) {
                        app_after_mutation(app,
                                           "El empleado quedo inactivo y su historial se conserva.");
                    } else {
                        ui_message("No se puede dar de baja", err, true);
                    }
                }
            }
            continue;
        }
        if (event.key == UI_KEY_ENTER) {
            if (count == 0) {
                ui_message("Sin seleccion", "No hay un empleado para mostrar.",
                           true);
            } else {
                employee_detail(app->library,
                                &app->library->employees[indices[selected]]);
            }
            continue;
        }
        if (event.key == UI_KEY_UP) {
            if (count > 0) {
                selected = selected == 0 ? count - 1 : selected - 1;
            }
        } else if (event.key == UI_KEY_DOWN) {
            if (count > 0) {
                selected = (selected + 1) % count;
            }
        } else if (event.key == UI_KEY_HOME) {
            selected = 0;
        } else if (event.key == UI_KEY_END && count > 0) {
            selected = count - 1;
        } else if (event.key == UI_KEY_PAGE_UP && count > 0) {
            selected = selected > (size_t)visible ? selected - (size_t)visible : 0;
        } else if (event.key == UI_KEY_PAGE_DOWN && count > 0) {
            selected += (size_t)visible;
            if (selected >= count) {
                selected = count - 1;
            }
        }
    }
}

static void loan_detail(const Library *library, const Loan *loan)
{
    char lines[10][200];
    const char *pointers[10];
    size_t count = 0;
    char loan_date[11];
    char due_date[11];
    char return_date[11];
    const Book *book = db_find_book_const(library, loan->book_id);
    const Student *student = db_find_student_const(library, loan->student_id);
    const Employee *employee = db_find_employee_const(library, loan->employee_id);

    date_format(loan->loan_date, loan_date);
    date_format(loan->due_date, due_date);
    snprintf(lines[count], sizeof(lines[count]), "ID: %d", loan->id);
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Libro: %s",
             book != NULL ? book->title : "?");
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Estudiante: %s %s",
             student != NULL ? student->first_name : "?",
             student != NULL ? student->last_name : "");
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]), "Empleado: %s %s",
             employee != NULL ? employee->first_name : "?",
             employee != NULL ? employee->last_name : "");
    pointers[count] = lines[count];
    count++;
    snprintf(lines[count], sizeof(lines[count]),
             "Prestamo: %s   Vencimiento: %s", loan_date, due_date);
    pointers[count] = lines[count];
    count++;
    if (loan->returned) {
        date_format(loan->return_date, return_date);
        snprintf(lines[count], sizeof(lines[count]),
                 "Estado: Devuelto   Fecha de devolucion: %s", return_date);
    } else {
        snprintf(lines[count], sizeof(lines[count]),
                 "Estado: %s   Dias de retraso: %d",
                 db_loan_status_label(db_loan_status(loan)),
                 db_loan_late_days(loan));
    }
    pointers[count] = lines[count];
    count++;
    show_detail("Prestamos", "Detalle del prestamo", pointers, count);
}

static void loan_filter_menu(App *app, LoanFilter *filter)
{
    const char *items[] = {
        "Todos", "Activos", "Vencidos", "Devueltos",
        "Filtrar por estudiante", "Filtrar por libro",
        "Filtrar por empleado", "Limpiar filtros"
    };
    int choice = ui_menu("Filtros de prestamos", "Selecciona un filtro",
                         items, 8, "Enter: aplicar   Esc: volver");
    char text[32];
    int id;

    if (choice < 0) {
        return;
    }
    switch (choice) {
        case 0:
            filter->status = LOAN_FILTER_ALL;
            break;
        case 1:
            filter->status = LOAN_FILTER_ACTIVE;
            break;
        case 2:
            filter->status = LOAN_FILTER_OVERDUE;
            break;
        case 3:
            filter->status = LOAN_FILTER_RETURNED;
            break;
        case 4:
            if (!ui_prompt_text("Filtrar por estudiante",
                                "ID (vacio para quitar)", "", text,
                                sizeof(text))) {
                return;
            }
            if (text[0] == '\0') {
                filter->student_id = 0;
            } else if (!parse_int(text, &id) ||
                       db_find_student_const(app->library, id) == NULL) {
                ui_message("Filtro invalido",
                           "El ID de estudiante no existe o no es numerico.",
                           true);
            } else {
                filter->student_id = id;
            }
            break;
        case 5:
            if (!ui_prompt_text("Filtrar por libro", "ID (vacio para quitar)",
                                "", text, sizeof(text))) {
                return;
            }
            if (text[0] == '\0') {
                filter->book_id = 0;
            } else if (!parse_int(text, &id) ||
                       db_find_book_const(app->library, id) == NULL) {
                ui_message("Filtro invalido",
                           "El ID de libro no existe o no es numerico.", true);
            } else {
                filter->book_id = id;
            }
            break;
        case 6:
            if (!ui_prompt_text("Filtrar por empleado",
                                "ID (vacio para quitar)", "", text,
                                sizeof(text))) {
                return;
            }
            if (text[0] == '\0') {
                filter->employee_id = 0;
            } else if (!parse_int(text, &id) ||
                       db_find_employee_const(app->library, id) == NULL) {
                ui_message("Filtro invalido",
                           "El ID de empleado no existe o no es numerico.", true);
            } else {
                filter->employee_id = id;
            }
            break;
        case 7:
            filter->status = LOAN_FILTER_ALL;
            filter->student_id = 0;
            filter->book_id = 0;
            filter->employee_id = 0;
            break;
        default:
            break;
    }
}

static void loan_filter_text(const LoanFilter *filter, char *out, size_t size)
{
    const char *status = "Todos";

    switch (filter->status) {
        case LOAN_FILTER_ACTIVE:
            status = "Activos";
            break;
        case LOAN_FILTER_OVERDUE:
            status = "Vencidos";
            break;
        case LOAN_FILTER_RETURNED:
            status = "Devueltos";
            break;
        default:
            status = "Todos";
            break;
    }
    snprintf(out, size, "Filtro: %s", status);
    if (filter->student_id != 0) {
        size_t used = strlen(out);
        snprintf(out + used, size - used, "  Estudiante: %d",
                 filter->student_id);
    }
    if (filter->book_id != 0) {
        size_t used = strlen(out);
        snprintf(out + used, size - used, "  Libro: %d", filter->book_id);
    }
    if (filter->employee_id != 0) {
        size_t used = strlen(out);
        snprintf(out + used, size - used, "  Empleado: %d",
                 filter->employee_id);
    }
}

static void new_loan(App *app)
{
    Option *books;
    Option *students;
    Option *employees;
    size_t book_count;
    size_t student_count;
    size_t employee_count;
    int book_id;
    int student_id;
    int employee_id;
    const Book *book;
    const Student *student;
    const Employee *employee;
    char message[512];
    char due_text[11];
    Date due;
    int loan_id = 0;
    char err[DB_ERROR_SIZE];

    books = book_options(app->library, &book_count, true);
    if (book_count == 0) {
        xfree(books);
        ui_message("Sin existencias",
                   "No hay libros activos con ejemplares disponibles.", true);
        return;
    }
    book_id = select_option("Paso 1: elegir libro", books, book_count);
    xfree(books);
    if (book_id < 0) {
        return;
    }
    students = student_options(app->library, &student_count);
    if (student_count == 0) {
        xfree(students);
        ui_message("Sin estudiantes",
                   "No hay estudiantes activos registrados.", true);
        return;
    }
    student_id = select_option("Paso 2: elegir estudiante", students,
                               student_count);
    xfree(students);
    if (student_id < 0) {
        return;
    }
    employees = employee_options(app->library, &employee_count);
    if (employee_count == 0) {
        xfree(employees);
        ui_message("Sin empleados",
                   "No hay empleados activos registrados.", true);
        return;
    }
    employee_id = select_option("Paso 3: elegir empleado", employees,
                                employee_count);
    xfree(employees);
    if (employee_id < 0) {
        return;
    }
    book = db_find_book_const(app->library, book_id);
    student = db_find_student_const(app->library, student_id);
    employee = db_find_employee_const(app->library, employee_id);
    due = date_add_days(date_today(), app->library->loan_days);
    date_format(due, due_text);
    snprintf(message, sizeof(message),
             "Libro: %s\nEstudiante: %s %s\nEmpleado: %s %s\nVence: %s\n\nConfirmar prestamo?",
             book != NULL ? book->title : "?",
             student != NULL ? student->first_name : "?",
             student != NULL ? student->last_name : "",
             employee != NULL ? employee->first_name : "?",
             employee != NULL ? employee->last_name : "", due_text);
    if (!ui_confirm("Paso 4: confirmar prestamo", message)) {
        return;
    }
    if (!db_create_loan(app->library, book_id, student_id, employee_id,
                        &loan_id, err, sizeof(err))) {
        ui_message("No se pudo registrar el prestamo", err, true);
        return;
    }
    snprintf(message, sizeof(message),
             "Prestamo #%d registrado. Vence el %s.", loan_id, due_text);
    app_after_mutation(app, message);
}

static void return_loan(App *app, const Loan *loan)
{
    char today_text[11];
    char text[32];
    char message[512];
    char err[DB_ERROR_SIZE];
    int late_days = 0;

    if (loan->returned) {
        ui_message("Prestamo ya devuelto",
                   "Este prestamo ya tiene una fecha de devolucion.", true);
        return;
    }
    date_format(date_today(), today_text);
    snprintf(message, sizeof(message),
             "Registrar la devolucion del prestamo #%d del libro '%s'?", loan->id,
             db_find_book_const(app->library, loan->book_id) != NULL
                 ? db_find_book_const(app->library, loan->book_id)->title
                 : "?");
    if (!ui_confirm("Registrar devolucion", message)) {
        return;
    }
    snprintf(text, sizeof(text), "%s", today_text);
    for (;;) {
        Date return_date;
        if (!ui_prompt_text("Fecha de devolucion", "AAAA-MM-DD", today_text,
                            text, sizeof(text))) {
            return;
        }
        if (!date_parse(text, &return_date)) {
            ui_message("Fecha invalida",
                       "Ingresa una fecha real en formato AAAA-MM-DD.", true);
            continue;
        }
        if (!db_return_loan(app->library, loan->id, return_date, &late_days,
                            err, sizeof(err))) {
            ui_message("No se pudo registrar la devolucion", err, true);
            return;
        }
        if (late_days > 0) {
            snprintf(message, sizeof(message),
                     "Devolucion registrada con %d dia(s) de retraso.", late_days);
        } else {
            snprintf(message, sizeof(message), "Devolucion registrada a tiempo.");
        }
        app_after_mutation(app, message);
        return;
    }
}

static void loans_screen(App *app)
{
    size_t selected = 0;
    size_t scroll = 0;
    LoanFilter filter = {LOAN_FILTER_ACTIVE, 0, 0, 0};
    size_t *indices = NULL;
    size_t capacity = 0;
    const UiTable table = {
        {"ID", "Libro", "Estudiante", "Empleado", "Prestamo", "Vence", "Estado"},
        {3, 16, 12, 10, 10, 10, 8},
        7
    };

    for (;;) {
        size_t count = 0;
        size_t i;
        int visible;
        UiEvent event;
        char filter_text[160];

        if (!ui_wait_size()) {
            xfree(indices);
            return;
        }
        if (app->library->loan_count > capacity) {
            capacity = app->library->loan_count;
            indices = xrealloc(indices, capacity * sizeof(size_t));
        }
        for (i = 0; i < app->library->loan_count; i++) {
            if (db_loan_matches_filter(app->library, &app->library->loans[i],
                                       &filter)) {
                indices[count++] = i;
            }
        }
        visible = ui_height() - 9;
        if (visible < 1) {
            visible = 1;
        }
        if (count == 0) {
            selected = 0;
            scroll = 0;
        } else {
            if (selected >= count) {
                selected = count - 1;
            }
            if (selected < scroll) {
                scroll = selected;
            }
            if (selected >= scroll + (size_t)visible) {
                scroll = selected - (size_t)visible + 1;
            }
        }

        ui_clear();
        ui_draw_header("Prestamos", app_state_label(app));
        loan_filter_text(&filter, filter_text, sizeof(filter_text));
        {
            unsigned long first = count == 0 ? 0 : (unsigned long)(scroll + 1);
            unsigned long last =
                count == 0
                    ? 0
                    : (unsigned long)(scroll + (size_t)visible > count
                                          ? count
                                          : scroll + (size_t)visible);
            ui_draw_textf(4, 2, "%s   Mostrando %lu-%lu de %lu", filter_text,
                          first, last, (unsigned long)count);
        }
        ui_table_header(&table, 5, 2, 75);
        if (count == 0) {
            ui_table_empty("No hay prestamos que coincidan con el filtro.",
                           8, 2, 75);
        } else {
            for (i = 0; i < (size_t)visible && scroll + i < count; i++) {
                const Loan *loan =
                    &app->library->loans[indices[scroll + i]];
                const Book *book = db_find_book_const(app->library,
                                                      loan->book_id);
                const Student *student = db_find_student_const(
                    app->library, loan->student_id);
                const Employee *employee = db_find_employee_const(
                    app->library, loan->employee_id);
                char id_text[16];
                char loan_date[11];
                char due_date[11];
                char student_text[64];
                char employee_text[64];
                const char *cells[7];

                snprintf(id_text, sizeof(id_text), "%d", loan->id);
                date_format(loan->loan_date, loan_date);
                date_format(loan->due_date, due_date);
                snprintf(student_text, sizeof(student_text), "%s %s",
                         student != NULL ? student->first_name : "?",
                         student != NULL ? student->last_name : "");
                snprintf(employee_text, sizeof(employee_text), "%s %s",
                         employee != NULL ? employee->first_name : "?",
                         employee != NULL ? employee->last_name : "");
                cells[0] = id_text;
                cells[1] = book != NULL ? book->title : "?";
                cells[2] = student_text;
                cells[3] = employee_text;
                cells[4] = loan_date;
                cells[5] = due_date;
                cells[6] = db_loan_status_label(db_loan_status(loan));
                ui_table_row(&table, 8 + (int)i, 2, 75, cells,
                             scroll + i == selected);
            }
        }
        ui_draw_footer("N: nuevo   D: devolver   F: filtros   H: historial   Enter: detalle   Esc: volver",
                       NULL);
        ui_flush();

        event = ui_read_key();
        if (event.key == UI_KEY_ESCAPE || event.key == UI_KEY_CTRL_C) {
            xfree(indices);
            return;
        }
        if (key_is(event, 'n')) {
            new_loan(app);
            continue;
        }
        if (key_is(event, 'd')) {
            if (count == 0) {
                ui_message("Sin seleccion",
                           "No hay un prestamo para devolver.", true);
            } else {
                return_loan(app, &app->library->loans[indices[selected]]);
            }
            continue;
        }
        if (key_is(event, 'f')) {
            loan_filter_menu(app, &filter);
            selected = 0;
            scroll = 0;
            continue;
        }
        if (key_is(event, 'h')) {
            filter.status = filter.status == LOAN_FILTER_ALL
                                ? LOAN_FILTER_ACTIVE
                                : LOAN_FILTER_ALL;
            selected = 0;
            scroll = 0;
            continue;
        }
        if (event.key == UI_KEY_ENTER) {
            if (count == 0) {
                ui_message("Sin seleccion",
                           "No hay un prestamo para mostrar.", true);
            } else {
                loan_detail(app->library,
                            &app->library->loans[indices[selected]]);
            }
            continue;
        }
        if (event.key == UI_KEY_UP) {
            if (count > 0) {
                selected = selected == 0 ? count - 1 : selected - 1;
            }
        } else if (event.key == UI_KEY_DOWN) {
            if (count > 0) {
                selected = (selected + 1) % count;
            }
        } else if (event.key == UI_KEY_HOME) {
            selected = 0;
        } else if (event.key == UI_KEY_END && count > 0) {
            selected = count - 1;
        } else if (event.key == UI_KEY_PAGE_UP && count > 0) {
            selected = selected > (size_t)visible ? selected - (size_t)visible : 0;
        } else if (event.key == UI_KEY_PAGE_DOWN && count > 0) {
            selected += (size_t)visible;
            if (selected >= count) {
                selected = count - 1;
            }
        }
    }
}

static void config_screen(App *app)
{
    char value[16];
    char error[DB_ERROR_SIZE] = "";
    UiField field;

    snprintf(value, sizeof(value), "%d", app->library->loan_days);
    field = (UiField){"Plazo en dias", value, sizeof(value), true, NULL};
    {
        int error_field = -1;

        for (;;) {
            int days;

            if (!ui_form("Configuracion", "Plazo para prestamos nuevos",
                         &field, 1, error, error_field)) {
                return;
            }
            error[0] = '\0';
            error_field = -1;
            if (!parse_int(value, &days)) {
                snprintf(error, sizeof(error),
                         "El plazo debe ser un numero entero.");
                error_field = 0;
                continue;
            }
            if (!db_set_loan_days(app->library, days, error, sizeof(error))) {
                error_field = 0;
                continue;
            }
            app_after_mutation(app, "El plazo de prestamo se actualizo.");
            return;
        }
    }
}

static bool confirm_exit(App *app)
{
    if (!app->dirty) {
        return true;
    }
    if (app_save(app, false)) {
        return true;
    }
    ui_message("Error al guardar", app->status, true);
    return ui_confirm("Salir sin guardar",
                      "El ultimo guardado fallo. Deseas salir y perder los cambios?");
}

int screens_run(Library *library, const char *data_path)
{
    App app;
    const char *items[] = {
        "Libros", "Estudiantes", "Empleados", "Prestamos",
        "Configuracion", "Guardar", "Acerca de", "Salir"
    };

    app.library = library;
    app.path = data_path;
    app.dirty = false;
    snprintf(app.status, sizeof(app.status), "Datos guardados.");

    for (;;) {
        int choice;

        if (!ui_wait_size()) {
            if (confirm_exit(&app)) {
                return 0;
            }
            continue;
        }
        choice = ui_menu("Menu principal", "Sistema de gestion bibliotecaria",
                         items, 8,
                         "Flechas: mover   Enter: abrir   Esc: salir");
        if (choice < 0) {
            if (confirm_exit(&app)) {
                return 0;
            }
            continue;
        }
        switch (choice) {
            case 0:
                books_screen(&app);
                break;
            case 1:
                students_screen(&app);
                break;
            case 2:
                employees_screen(&app);
                break;
            case 3:
                loans_screen(&app);
                break;
            case 4:
                config_screen(&app);
                break;
            case 5:
                if (app_save(&app, true)) {
                    ui_message("Guardado", "Los datos se guardaron correctamente.",
                               false);
                } else {
                    ui_message("Error al guardar", app.status, true);
                }
                break;
            case 6:
                ui_message("Acerca de",
                           "Biblioteca ITLA\nVersion 1.0\nFundamentos de Programacion\nDatos: biblioteca.json",
                           false);
                break;
            case 7:
                if (confirm_exit(&app)) {
                    return 0;
                }
                break;
            default:
                break;
        }
    }
}
