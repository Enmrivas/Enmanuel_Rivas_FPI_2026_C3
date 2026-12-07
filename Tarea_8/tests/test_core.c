#include "db.h"
#include "dates.h"
#include "json.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

static int checks = 0;
static int failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        checks++;                                                               \
        if (!(condition)) {                                                     \
            failures++;                                                         \
            fprintf(stderr, "FALLO %s:%d: %s\n", __FILE__, __LINE__,           \
                    #condition);                                                \
        }                                                                       \
    } while (0)

#define CHECK_INT(actual, expected)                                             \
    do {                                                                        \
        long long a_ = (long long)(actual);                                     \
        long long e_ = (long long)(expected);                                   \
        checks++;                                                               \
        if (a_ != e_) {                                                         \
            failures++;                                                         \
            fprintf(stderr, "FALLO %s:%d: %s = %lld, esperado %lld\n",         \
                    __FILE__, __LINE__, #actual, a_, e_);                       \
        }                                                                       \
    } while (0)

#define CHECK_STR(actual, expected)                                             \
    do {                                                                        \
        const char *a_ = (actual);                                              \
        const char *e_ = (expected);                                            \
        checks++;                                                               \
        if (a_ == NULL || e_ == NULL || strcmp(a_, e_) != 0) {                  \
            failures++;                                                         \
            fprintf(stderr, "FALLO %s:%d: %s = \"%s\", esperado \"%s\"\n",     \
                    __FILE__, __LINE__, #actual, a_ ? a_ : "(null)",            \
                    e_ ? e_ : "(null)");                                        \
        }                                                                       \
    } while (0)

static void test_util(void)
{
    char text[] = "  hola mundo  ";
    char small[8];
    int number = 0;
    StrBuf sb;
    char *data = NULL;
    size_t length = 0;
    char error[256];
    const char *file_a = "tests/tmp_util_a.txt";
    const char *file_b = "tests/tmp_util_b.txt";

    CHECK_STR(str_trim(text), "hola mundo");
    CHECK(str_empty(""));
    CHECK(!str_empty("x"));
    CHECK(parse_int(" 42 ", &number));
    CHECK_INT(number, 42);
    CHECK(!parse_int("42x", &number));
    CHECK(!parse_int("", &number));
    CHECK(!parse_int("999999999999999999999", &number));

    CHECK_INT(utf8_strlen("García"), 6);
    CHECK_INT(utf8_strlen("niño"), 4);
    CHECK_INT(utf8_strlen("ñ"), 1);
    CHECK_INT(utf8_strlen(""), 0);
    CHECK(utf8_valid("García Márquez"));
    CHECK(utf8_valid("ñandú"));
    CHECK(!utf8_valid("\xC3"));

    memset(small, 'X', sizeof(small));
    utf8_copy(small, sizeof(small), "año", 2);
    CHECK_STR(small, "añ");

    CHECK(str_contains_fold("Gabriel García Márquez", "garcia"));
    CHECK(str_contains_fold("Gabriel García Márquez", "GARCÍA"));
    CHECK(str_contains_fold("Gabriel García Márquez", "marquez"));
    CHECK(str_contains_fold("niño", "NINO"));
    CHECK(!str_contains_fold("Gabriel García Márquez", "borges"));
    CHECK(str_contains_fold("cualquier cosa", ""));
    CHECK(str_ieq_fold("Pérez", "perez"));
    CHECK(str_ieq_fold("NIÑO", "nino"));
    CHECK(!str_ieq_fold("Pérez", "peres"));

    CHECK(sb_init(&sb));
    CHECK(sb_append(&sb, "Hola"));
    CHECK(sb_append_char(&sb, ' '));
    CHECK(sb_appendf(&sb, "%s %d", "mundo", 8));
    CHECK_STR(sb.data, "Hola mundo 8");
    sb_free(&sb);

    CHECK(write_file(file_a, "contenido de prueba\n", 20, error, sizeof(error)));
    CHECK(file_exists(file_a));
    CHECK(read_file(file_a, &data, &length, error, sizeof(error)));
    CHECK_INT(length, 20);
    CHECK_STR(data, "contenido de prueba\n");
    xfree(data);
    CHECK(copy_file(file_a, file_b, error, sizeof(error)));
    CHECK(file_exists(file_b));
    CHECK(rename_replace(file_b, file_a, error, sizeof(error)));
    CHECK(file_exists(file_a));
    CHECK(!file_exists(file_b));
    CHECK(remove_file(file_a));
    CHECK(!file_exists(file_a));
}

static void test_db_entities(void)
{
    Library lib;
    BookInput book_input;
    StudentInput student_input;
    EmployeeInput employee_input;
    char title[64];
    char author[64];
    char isbn[32];
    char err[DB_ERROR_SIZE];
    int id = 0;
    int student_id = 0;
    int employee_id = 0;
    int i;

    library_init(&lib);
    CHECK_INT(lib.loan_days, DEFAULT_LOAN_DAYS);
    CHECK_INT(lib.book_count, 0);
    CHECK_INT(lib.student_count, 0);
    CHECK_INT(lib.employee_count, 0);
    CHECK_INT(lib.loan_count, 0);
    CHECK_INT(lib.next_book_id, 1);
    CHECK(lib.books == NULL);

    for (i = 1; i <= 10; i++) {
        snprintf(title, sizeof(title), "Libro %d", i);
        snprintf(author, sizeof(author), "Autor %d", i);
        snprintf(isbn, sizeof(isbn), "ISBN-%03d", i);
        book_input = (BookInput){
            title, author, isbn, "Categoria", 2000 + i, i
        };
        CHECK(db_add_book(&lib, &book_input, &id, err, sizeof(err)));
        CHECK_INT(id, i);
        CHECK_INT(lib.books[i - 1].id, i);
        CHECK_INT(lib.books[i - 1].available_copies, i);
        CHECK(lib.books[i - 1].active);
    }
    CHECK_INT(lib.book_count, 10);
    CHECK(lib.book_capacity >= 10);

    book_input = (BookInput){
        "Otro", "Otro autor", "ISBN-001", "Otra", 2020, 1
    };
    CHECK(!db_add_book(&lib, &book_input, &id, err, sizeof(err)));
    CHECK(strstr(err, "ISBN") != NULL);
    CHECK(strstr(err, "Libro 1") != NULL);

    book_input = (BookInput){
        "   ", "Autor", "", "", 2020, 1
    };
    CHECK(!db_add_book(&lib, &book_input, &id, err, sizeof(err)));
    CHECK(strstr(err, "titulo") != NULL);

    book_input = (BookInput){
        "Libro invalido", "Autor", "", "", 999, 1
    };
    CHECK(!db_add_book(&lib, &book_input, &id, err, sizeof(err)));
    CHECK(strstr(err, "anio") != NULL);

    book_input = (BookInput){
        "Libro invalido", "Autor", "", "", 2020, 0
    };
    CHECK(!db_add_book(&lib, &book_input, &id, err, sizeof(err)));
    CHECK(strstr(err, "ejemplares") != NULL);

    book_input = (BookInput){
        "Libro Uno editado", "Autora Uno", "ISBN-001", "Ensayo", 1999, 5
    };
    CHECK(db_update_book(&lib, 1, &book_input, err, sizeof(err)));
    CHECK_INT(lib.books[0].id, 1);
    CHECK_STR(lib.books[0].title, "Libro Uno editado");
    CHECK_STR(lib.books[0].author, "Autora Uno");
    CHECK_INT(lib.books[0].total_copies, 5);
    CHECK_INT(lib.books[0].available_copies, 5);
    CHECK_INT(lib.book_count, 10);

    book_input = (BookInput){
        "Libro Dos editado", "Autor Dos", "ISBN-001", "Categoria", 2002, 2
    };
    CHECK(!db_update_book(&lib, 2, &book_input, err, sizeof(err)));
    CHECK(strstr(err, "ISBN") != NULL);
    CHECK_STR(lib.books[1].title, "Libro 2");

    CHECK(db_deactivate_book(&lib, 10, err, sizeof(err)));
    CHECK(!lib.books[9].active);
    CHECK(!db_deactivate_book(&lib, 10, err, sizeof(err)));
    CHECK(!db_update_book(&lib, 10, &book_input, err, sizeof(err)));

    book_input = (BookInput){
        "Libro Once", "Autor Once", "ISBN-011", "Categoria", 2021, 1
    };
    CHECK(db_add_book(&lib, &book_input, &id, err, sizeof(err)));
    CHECK_INT(id, 11);
    CHECK_INT(lib.next_book_id, 12);

    lib.next_book_id = 1;
    library_recompute_next_ids(&lib);
    CHECK_INT(lib.next_book_id, 12);

    student_input = (StudentInput){
        "2026-0001", "Ana", "Pérez", "Software",
        "ana@itla.edu.do", "809-555-0101"
    };
    CHECK(db_add_student(&lib, &student_input, &student_id, err, sizeof(err)));
    CHECK_INT(student_id, 1);
    CHECK(lib.students[0].active);
    CHECK_STR(lib.students[0].last_name, "Pérez");

    student_input = (StudentInput){
        "2026-0001", "Otra", "Persona", "Redes", "", ""
    };
    CHECK(!db_add_student(&lib, &student_input, &student_id, err, sizeof(err)));
    CHECK(strstr(err, "matricula") != NULL);
    CHECK(strstr(err, "Ana") != NULL);

    student_input = (StudentInput){
        "2026-0002", "Luis", "Gómez", "Software", "correo-invalido", ""
    };
    CHECK(!db_add_student(&lib, &student_input, &student_id, err, sizeof(err)));
    CHECK(strstr(err, "correo") != NULL);

    student_input = (StudentInput){
        "2026-0002", "  ", "Gómez", "Software", "", ""
    };
    CHECK(!db_add_student(&lib, &student_input, &student_id, err, sizeof(err)));
    CHECK(strstr(err, "nombre") != NULL);

    student_input = (StudentInput){
        "2026-0002", "Luis", "Gómez", "Redes", "", ""
    };
    CHECK(db_add_student(&lib, &student_input, &student_id, err, sizeof(err)));
    CHECK_INT(student_id, 2);
    student_input = (StudentInput){
        "2026-0001", "Luis", "Gómez", "Redes", "", ""
    };
    CHECK(!db_update_student(&lib, 2, &student_input, err, sizeof(err)));
    CHECK(strstr(err, "matricula") != NULL);
    CHECK_STR(lib.students[1].matricula, "2026-0002");

    student_input = (StudentInput){
        "2026-0001", "Ana María", "Pérez", "Software",
        "ana.perez@itla.edu.do", "809-555-0102"
    };
    CHECK(db_update_student(&lib, 1, &student_input, err, sizeof(err)));
    CHECK_STR(lib.students[0].first_name, "Ana María");
    CHECK_STR(lib.students[0].email, "ana.perez@itla.edu.do");
    CHECK_INT(lib.students[0].id, 1);

    CHECK(db_deactivate_student(&lib, 1, err, sizeof(err)));
    CHECK(!lib.students[0].active);
    CHECK(!db_update_student(&lib, 1, &student_input, err, sizeof(err)));
    CHECK(!db_deactivate_student(&lib, 1, err, sizeof(err)));

    employee_input = (EmployeeInput){
        "EMP-001", "Luis", "Gómez", "Bibliotecario",
        "luis@itla.edu.do", "809-555-0202"
    };
    CHECK(db_add_employee(&lib, &employee_input, &employee_id, err, sizeof(err)));
    CHECK_INT(employee_id, 1);
    CHECK(lib.employees[0].active);

    employee_input = (EmployeeInput){
        "EMP-001", "Otro", "Empleado", "Auxiliar", "", ""
    };
    CHECK(!db_add_employee(&lib, &employee_input, &employee_id, err, sizeof(err)));
    CHECK(strstr(err, "codigo") != NULL);
    CHECK(strstr(err, "Luis") != NULL);

    employee_input = (EmployeeInput){
        "EMP-002", "Marta", "Díaz", "Auxiliar", "marta@", ""
    };
    CHECK(!db_add_employee(&lib, &employee_input, &employee_id, err, sizeof(err)));
    CHECK(strstr(err, "correo") != NULL);

    employee_input = (EmployeeInput){
        "EMP-002", "Marta", "Díaz", "  ", "", ""
    };
    CHECK(!db_add_employee(&lib, &employee_input, &employee_id, err, sizeof(err)));
    CHECK(strstr(err, "cargo") != NULL);

    employee_input = (EmployeeInput){
        "EMP-001", "Luis Alberto", "Gómez", "Jefe de sala",
        "luis.gomez@itla.edu.do", "809-555-0203"
    };
    CHECK(db_update_employee(&lib, 1, &employee_input, err, sizeof(err)));
    CHECK_STR(lib.employees[0].first_name, "Luis Alberto");
    CHECK_STR(lib.employees[0].position, "Jefe de sala");
    CHECK_INT(lib.employees[0].id, 1);

    employee_input = (EmployeeInput){
        "EMP-002", "Marta", "Díaz", "Auxiliar", "", ""
    };
    CHECK(db_add_employee(&lib, &employee_input, &employee_id, err, sizeof(err)));
    CHECK_INT(employee_id, 2);
    employee_input = (EmployeeInput){
        "EMP-001", "Marta", "Díaz", "Auxiliar", "", ""
    };
    CHECK(!db_update_employee(&lib, 2, &employee_input, err, sizeof(err)));
    CHECK(strstr(err, "codigo") != NULL);
    CHECK_STR(lib.employees[1].code, "EMP-002");

    CHECK(db_deactivate_employee(&lib, 1, err, sizeof(err)));
    CHECK(!lib.employees[0].active);
    CHECK(!db_update_employee(&lib, 1, &employee_input, err, sizeof(err)));

    CHECK(db_validate_integrity(&lib, err, sizeof(err)));
    library_free(&lib);
    CHECK(lib.books == NULL);
    CHECK(lib.students == NULL);
    CHECK(lib.employees == NULL);
    CHECK(lib.loans == NULL);
    CHECK_INT(lib.book_count, 0);
}

static int count_filtered_loans(const Library *lib, const LoanFilter *filter)
{
    int count = 0;
    size_t i;

    for (i = 0; i < lib->loan_count; i++) {
        if (db_loan_matches_filter(lib, &lib->loans[i], filter)) {
            count++;
        }
    }
    return count;
}

static void test_db_loans(void)
{
    Library lib;
    BookInput book_input;
    StudentInput student_input;
    EmployeeInput employee_input;
    LoanFilter filter;
    Date today;
    Date expected_due;
    int book_a = 0;
    int book_b = 0;
    int book_c = 0;
    int student_a = 0;
    int student_b = 0;
    int student_c = 0;
    int employee_a = 0;
    int employee_b = 0;
    int loan_id = 0;
    int late_days = -1;
    char err[DB_ERROR_SIZE];

    library_init(&lib);
    today = date_today();
    CHECK(date_is_valid(today));

    book_input = (BookInput){
        "Libro A", "Autor A", "ISBN-A", "Categoria", 2020, 2
    };
    CHECK(db_add_book(&lib, &book_input, &book_a, err, sizeof(err)));
    book_input = (BookInput){
        "Libro B", "Autor B", "ISBN-B", "Categoria", 2020, 1
    };
    CHECK(db_add_book(&lib, &book_input, &book_b, err, sizeof(err)));
    book_input = (BookInput){
        "Libro C", "Autor C", "ISBN-C", "Categoria", 2020, 1
    };
    CHECK(db_add_book(&lib, &book_input, &book_c, err, sizeof(err)));

    student_input = (StudentInput){
        "S-001", "Ana", "Pérez", "Software", "", ""
    };
    CHECK(db_add_student(&lib, &student_input, &student_a, err, sizeof(err)));
    student_input = (StudentInput){
        "S-002", "Beto", "Díaz", "Redes", "", ""
    };
    CHECK(db_add_student(&lib, &student_input, &student_b, err, sizeof(err)));
    student_input = (StudentInput){
        "S-003", "Carla", "Núñez", "Multimedia", "", ""
    };
    CHECK(db_add_student(&lib, &student_input, &student_c, err, sizeof(err)));

    employee_input = (EmployeeInput){
        "E-001", "Luis", "Gómez", "Bibliotecario", "", ""
    };
    CHECK(db_add_employee(&lib, &employee_input, &employee_a, err, sizeof(err)));
    employee_input = (EmployeeInput){
        "E-002", "Marta", "Díaz", "Auxiliar", "", ""
    };
    CHECK(db_add_employee(&lib, &employee_input, &employee_b, err, sizeof(err)));

    /* Prestamo valido: vencimiento y disponibilidad. */
    CHECK(db_create_loan(&lib, book_a, student_a, employee_a, &loan_id,
                         err, sizeof(err)));
    CHECK_INT(loan_id, 1);
    CHECK_INT(lib.loan_count, 1);
    CHECK(!lib.loans[0].returned);
    CHECK_INT(date_compare(lib.loans[0].loan_date, today), 0);
    expected_due = date_add_days(today, DEFAULT_LOAN_DAYS);
    CHECK_INT(date_compare(lib.loans[0].due_date, expected_due), 0);
    CHECK_INT(db_find_book(&lib, book_a)->available_copies, 1);
    CHECK_INT(db_active_loans_for_book(&lib, book_a), 1);
    CHECK_INT(db_loan_status(&lib.loans[0]), LOAN_ACTIVE);
    CHECK_INT(db_loan_late_days(&lib.loans[0]), 0);

    /* Fechas incoherentes detectadas por la validacion de integridad. */
    lib.loans[0].due_date = lib.loans[0].loan_date;
    CHECK(!db_validate_integrity(&lib, err, sizeof(err)));
    CHECK(strstr(err, "vencimiento") != NULL);
    lib.loans[0].due_date = expected_due;
    lib.loans[0].loan_date = date_add_days(today, 1);
    CHECK(!db_validate_integrity(&lib, err, sizeof(err)));
    CHECK(strstr(err, "futura") != NULL);
    lib.loans[0].loan_date = today;
    CHECK(db_validate_integrity(&lib, err, sizeof(err)));

    /* Duplicado activo del mismo libro y estudiante. */
    CHECK(!db_create_loan(&lib, book_a, student_a, employee_a, &loan_id,
                          err, sizeof(err)));
    CHECK(strstr(err, "prestamo #1") != NULL);
    CHECK_INT(lib.loan_count, 1);
    CHECK_INT(db_find_book(&lib, book_a)->available_copies, 1);

    /* Sin existencias. */
    CHECK(db_create_loan(&lib, book_b, student_b, employee_a, &loan_id,
                         err, sizeof(err)));
    CHECK_INT(loan_id, 2);
    CHECK_INT(db_find_book(&lib, book_b)->available_copies, 0);
    CHECK(!db_create_loan(&lib, book_b, student_a, employee_a, &loan_id,
                          err, sizeof(err)));
    CHECK(strstr(err, "No hay ejemplares") != NULL);
    CHECK_INT(lib.loan_count, 2);
    CHECK_INT(db_find_book(&lib, book_b)->available_copies, 0);

    /* Entidades inactivas. */
    CHECK(db_deactivate_book(&lib, book_c, err, sizeof(err)));
    CHECK(!db_create_loan(&lib, book_c, student_a, employee_a, &loan_id,
                          err, sizeof(err)));
    CHECK(strstr(err, "libro") != NULL);
    CHECK(db_deactivate_student(&lib, student_c, err, sizeof(err)));
    CHECK(!db_create_loan(&lib, book_a, student_c, employee_a, &loan_id,
                          err, sizeof(err)));
    CHECK(strstr(err, "estudiante") != NULL);

    /* Un empleado puede darse de baja aunque tenga prestamos. */
    CHECK(db_deactivate_employee(&lib, employee_a, err, sizeof(err)));
    CHECK_INT(db_loans_for_employee(&lib, employee_a), 2);
    CHECK(!db_create_loan(&lib, book_a, student_b, employee_a, &loan_id,
                          err, sizeof(err)));
    CHECK(strstr(err, "empleado") != NULL);

    /* Libro y estudiante con prestamos activos no se dan de baja. */
    CHECK(!db_deactivate_book(&lib, book_a, err, sizeof(err)));
    CHECK(strstr(err, "prestamo") != NULL);
    CHECK(lib.books[0].active);
    CHECK(!db_deactivate_student(&lib, student_a, err, sizeof(err)));
    CHECK(strstr(err, "prestamo") != NULL);
    CHECK(lib.students[0].active);

    /* Devolucion normal y doble devolucion. */
    CHECK(db_return_loan(&lib, 1, today, &late_days, err, sizeof(err)));
    CHECK_INT(late_days, 0);
    CHECK(lib.loans[0].returned);
    CHECK_INT(date_compare(lib.loans[0].return_date, today), 0);
    CHECK_INT(db_find_book(&lib, book_a)->available_copies, 2);
    CHECK_INT(db_loan_status(&lib.loans[0]), LOAN_RETURNED);
    CHECK(!db_return_loan(&lib, 1, today, &late_days, err, sizeof(err)));
    CHECK(strstr(err, "ya fue devuelto") != NULL);

    /* Devolucion con fecha anterior al prestamo y futura. */
    CHECK(db_create_loan(&lib, book_a, student_a, employee_b, &loan_id,
                         err, sizeof(err)));
    CHECK_INT(loan_id, 3);
    CHECK(!db_return_loan(&lib, 3, date_add_days(today, -1), &late_days,
                          err, sizeof(err)));
    CHECK(strstr(err, "anterior") != NULL);
    CHECK(!db_return_loan(&lib, 3, date_add_days(today, 1), &late_days,
                          err, sizeof(err)));
    CHECK(strstr(err, "posterior") != NULL);
    CHECK(!lib.loans[2].returned);

    /* Cambio de plazo: solo afecta prestamos nuevos. */
    CHECK(db_set_loan_days(&lib, 21, err, sizeof(err)));
    CHECK_INT(lib.loan_days, 21);
    CHECK(!db_set_loan_days(&lib, 0, err, sizeof(err)));
    CHECK(!db_set_loan_days(&lib, 366, err, sizeof(err)));
    CHECK_INT(lib.loan_days, 21);
    CHECK(db_create_loan(&lib, book_a, student_b, employee_b, &loan_id,
                         err, sizeof(err)));
    CHECK_INT(loan_id, 4);
    expected_due = date_add_days(today, 21);
    CHECK_INT(date_compare(lib.loans[3].due_date, expected_due), 0);
    CHECK_INT(date_compare(lib.loans[2].due_date, date_add_days(today, 14)), 0);
    CHECK_INT(date_compare(lib.loans[1].due_date, date_add_days(today, 14)), 0);
    CHECK_INT(db_find_book(&lib, book_a)->available_copies, 0);

    /* Estados: vencido y vence hoy. */
    lib.loans[2].loan_date = date_add_days(today, -15);
    lib.loans[2].due_date = date_add_days(today, -1);
    CHECK_INT(db_loan_status(&lib.loans[2]), LOAN_OVERDUE);
    CHECK_INT(db_loan_late_days(&lib.loans[2]), 1);
    lib.loans[3].loan_date = date_add_days(today, -21);
    lib.loans[3].due_date = today;
    CHECK_INT(db_loan_status(&lib.loans[3]), LOAN_ACTIVE);
    CHECK_INT(db_loan_late_days(&lib.loans[3]), 0);

    /* Filtros por estado, estudiante, libro y empleado. */
    filter = (LoanFilter){LOAN_FILTER_ALL, 0, 0, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 4);
    filter = (LoanFilter){LOAN_FILTER_ACTIVE, 0, 0, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 3);
    filter = (LoanFilter){LOAN_FILTER_OVERDUE, 0, 0, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 1);
    filter = (LoanFilter){LOAN_FILTER_RETURNED, 0, 0, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 1);
    filter = (LoanFilter){LOAN_FILTER_ALL, student_a, 0, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 2);
    filter = (LoanFilter){LOAN_FILTER_ALL, 0, book_b, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 1);
    filter = (LoanFilter){LOAN_FILTER_ALL, 0, 0, employee_a};
    CHECK_INT(count_filtered_loans(&lib, &filter), 2);
    filter = (LoanFilter){LOAN_FILTER_OVERDUE, student_a, 0, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 1);

    /* Devolucion tardia. */
    CHECK(db_return_loan(&lib, 3, today, &late_days, err, sizeof(err)));
    CHECK_INT(late_days, 1);
    CHECK_INT(db_loan_status(&lib.loans[2]), LOAN_RETURNED);
    CHECK_INT(db_loan_late_days(&lib.loans[2]), 1);
    CHECK_INT(db_find_book(&lib, book_a)->available_copies, 1);
    CHECK(db_return_loan(&lib, 4, today, &late_days, err, sizeof(err)));
    CHECK_INT(late_days, 0);
    CHECK(db_return_loan(&lib, 2, today, &late_days, err, sizeof(err)));
    CHECK_INT(late_days, 0);
    CHECK_INT(db_find_book(&lib, book_a)->available_copies, 2);
    CHECK_INT(db_find_book(&lib, book_b)->available_copies, 1);

    /* El historial conserva entidades inactivas. */
    CHECK(db_deactivate_student(&lib, student_a, err, sizeof(err)));
    CHECK(db_deactivate_book(&lib, book_a, err, sizeof(err)));
    CHECK(!lib.students[0].active);
    CHECK(!lib.books[0].active);
    CHECK_INT(db_loans_for_student(&lib, student_a), 2);
    CHECK_INT(db_loans_for_book(&lib, book_a), 3);
    filter = (LoanFilter){LOAN_FILTER_ALL, student_a, book_a, 0};
    CHECK_INT(count_filtered_loans(&lib, &filter), 2);

    /* Recalculo defensivo de la disponibilidad. */
    lib.books[0].available_copies = 99;
    lib.books[1].available_copies = -5;
    db_recalculate_availability(&lib);
    CHECK_INT(lib.books[0].available_copies, 2);
    CHECK_INT(lib.books[1].available_copies, 1);

    CHECK(db_validate_integrity(&lib, err, sizeof(err)));
    library_free(&lib);
}

static void test_book_copy_rules(void)
{
    Library lib;
    BookInput book_input;
    StudentInput student_input;
    EmployeeInput employee_input;
    char err[DB_ERROR_SIZE];
    int book_id = 0;
    int student_a = 0;
    int student_b = 0;
    int employee_id = 0;
    int loan_id = 0;

    library_init(&lib);
    book_input = (BookInput){
        "Libro copias", "Autor", "ISBN-COPIAS", "Categoria", 2020, 2
    };
    CHECK(db_add_book(&lib, &book_input, &book_id, err, sizeof(err)));
    student_input = (StudentInput){
        "COP-001", "Ana", "Pérez", "Software", "", ""
    };
    CHECK(db_add_student(&lib, &student_input, &student_a, err, sizeof(err)));
    student_input = (StudentInput){
        "COP-002", "Beto", "Díaz", "Redes", "", ""
    };
    CHECK(db_add_student(&lib, &student_input, &student_b, err, sizeof(err)));
    employee_input = (EmployeeInput){
        "COP-EMP", "Luis", "Gómez", "Bibliotecario", "", ""
    };
    CHECK(db_add_employee(&lib, &employee_input, &employee_id, err,
                          sizeof(err)));

    CHECK(db_create_loan(&lib, book_id, student_a, employee_id, &loan_id,
                         err, sizeof(err)));
    CHECK_INT(db_find_book(&lib, book_id)->available_copies, 1);

    book_input.total_copies = 3;
    CHECK(db_update_book(&lib, book_id, &book_input, err, sizeof(err)));
    CHECK_INT(db_find_book(&lib, book_id)->total_copies, 3);
    CHECK_INT(db_find_book(&lib, book_id)->available_copies, 2);

    CHECK(db_create_loan(&lib, book_id, student_b, employee_id, &loan_id,
                         err, sizeof(err)));
    CHECK_INT(db_find_book(&lib, book_id)->available_copies, 1);

    book_input.total_copies = 1;
    CHECK(!db_update_book(&lib, book_id, &book_input, err, sizeof(err)));
    CHECK(strstr(err, "reducir") != NULL);
    CHECK_INT(db_find_book(&lib, book_id)->total_copies, 3);
    CHECK_INT(db_find_book(&lib, book_id)->available_copies, 1);

    library_free(&lib);
}

static void test_json_parser(void)
{
    JsonError error;
    JsonValue *root;
    const JsonValue *array;
    const JsonValue *object;
    const JsonValue *value;
    int number = 0;
    bool boolean = false;
    char depth_json[80];
    size_t i;
    const char *valid =
        "{\"a\": [1, 2.5, true, false, null, \"x\\u00F1\\n\\\"\\\\\"], "
        "\"b\": {\"c\": -3e2}, \"emoji\": \"\\uD83D\\uDE00\"}";

    root = json_parse(valid, strlen(valid), &error);
    CHECK(root != NULL);
    if (root == NULL) {
        return;
    }
    CHECK_INT(root->type, JSON_OBJECT);
    array = json_object_get(root, "a");
    CHECK(array != NULL);
    CHECK_INT(array->type, JSON_ARRAY);
    CHECK_INT(array->as.array.count, 6);
    CHECK(json_get_int(array->as.array.items[0], &number));
    CHECK_INT(number, 1);
    CHECK(!json_get_int(array->as.array.items[1], &number));
    CHECK(json_get_bool(array->as.array.items[2], &boolean));
    CHECK(boolean);
    CHECK(json_get_bool(array->as.array.items[3], &boolean));
    CHECK(!boolean);
    CHECK_INT(array->as.array.items[4]->type, JSON_NULL);
    CHECK_STR(json_get_string(array->as.array.items[5]), "xñ\n\"\\");
    CHECK(json_get_string(array->as.array.items[0]) == NULL);

    object = json_object_get(root, "b");
    CHECK(object != NULL);
    value = json_object_get(object, "c");
    CHECK(json_get_int(value, &number));
    CHECK_INT(number, -300);
    CHECK(json_object_get(object, "inexistente") == NULL);
    CHECK_STR(json_get_string(json_object_get(root, "emoji")),
              "\xF0\x9F\x98\x80");
    json_free(root);

    root = json_parse("{\"a\": 1, \"a\": 2}", 17, &error);
    CHECK(root == NULL);
    CHECK(strstr(error.message, "duplicada") != NULL);
    CHECK_INT(error.line, 1);

    root = json_parse("{\"a\": 1,}", 9, &error);
    CHECK(root == NULL);
    CHECK(strstr(error.message, "Coma final") != NULL);

    root = json_parse("{\"a\": [1, 2}", 12, &error);
    CHECK(root == NULL);
    CHECK(strstr(error.message, "esperaba") != NULL);

    root = json_parse("{} texto", 8, &error);
    CHECK(root == NULL);
    CHECK(strstr(error.message, "adicional") != NULL);

    root = json_parse("{\"a\": \"\\q\"}", 11, &error);
    CHECK(root == NULL);
    CHECK(strstr(error.message, "Escape") != NULL);

    root = json_parse("{\"a\": \"\\uD800\"}", 15, &error);
    CHECK(root == NULL);
    CHECK(strstr(error.message, "surrogate") != NULL);

    root = json_parse("01", 2, &error);
    CHECK(root == NULL);

    root = json_parse("-", 1, &error);
    CHECK(root == NULL);

    root = json_parse("\xEF\xBB\xBF{\"a\": 1}", 11, &error);
    CHECK(root != NULL);
    json_free(root);

    for (i = 0; i < 33; i++) {
        depth_json[i] = '[';
    }
    depth_json[33] = '0';
    for (i = 0; i < 33; i++) {
        depth_json[34 + i] = ']';
    }
    depth_json[67] = '\0';
    root = json_parse(depth_json, strlen(depth_json), &error);
    CHECK(root == NULL);
    CHECK(strstr(error.message, "profundidad") != NULL);

    root = json_parse(NULL, 0, &error);
    CHECK(root == NULL);
}

static void test_json_persistence(void)
{
    Library lib;
    Library loaded;
    Library backup;
    BookInput book_input;
    StudentInput student_input;
    EmployeeInput employee_input;
    StrBuf serialized;
    char err[DB_ERROR_SIZE];
    char *backup_path = "tests/tmp_biblioteca.json.bak";
    char *main_path = "tests/tmp_biblioteca.json";
    char *temp_path = "tests/tmp_biblioteca.json.tmp";
    int book_id = 0;
    int student_id = 0;
    int employee_id = 0;
    int loan_id = 0;
    const char *future_version =
        "{\"version\":2,\"config\":{\"dias_prestamo\":14},"
        "\"libros\":[],\"estudiantes\":[],\"empleados\":[],\"prestamos\":[]}";
    const char *duplicate_ids =
        "{\"version\":1,\"config\":{\"dias_prestamo\":14},"
        "\"libros\":[{\"id\":1,\"titulo\":\"Uno\",\"autor\":\"A\","
        "\"isbn\":\"\",\"categoria\":\"\",\"anio\":2020,\"ejemplares\":1,"
        "\"activo\":true},{\"id\":1,\"titulo\":\"Dos\",\"autor\":\"B\","
        "\"isbn\":\"\",\"categoria\":\"\",\"anio\":2020,\"ejemplares\":1,"
        "\"activo\":true}],\"estudiantes\":[],\"empleados\":[],"
        "\"prestamos\":[]}";
    const char *orphan_loan =
        "{\"version\":1,\"config\":{\"dias_prestamo\":14},"
        "\"libros\":[],\"estudiantes\":[],\"empleados\":[],"
        "\"prestamos\":[{\"id\":1,\"libro_id\":99,\"estudiante_id\":1,"
        "\"empleado_id\":1,\"fecha_prestamo\":\"2026-01-01\","
        "\"fecha_vencimiento\":\"2026-01-15\",\"fecha_devolucion\":null}]}";

    remove_file(main_path);
    remove_file(backup_path);
    remove_file(temp_path);

    library_init(&lib);
    book_input = (BookInput){
        "Cien años \"de\" soledad\\tomo\nsegunda línea", "Gabriel García Márquez",
        "978-0307474728", "Novela", 1967, 2
    };
    CHECK(db_add_book(&lib, &book_input, &book_id, err, sizeof(err)));
    student_input = (StudentInput){
        "2026-0001", "Ana", "Pérez", "Software", "ana@itla.edu.do",
        "809-555-0101"
    };
    CHECK(db_add_student(&lib, &student_input, &student_id, err, sizeof(err)));
    employee_input = (EmployeeInput){
        "EMP-001", "Luis", "Gómez", "Bibliotecario", "luis@itla.edu.do",
        "809-555-0202"
    };
    CHECK(db_add_employee(&lib, &employee_input, &employee_id, err, sizeof(err)));
    CHECK(db_create_loan(&lib, book_id, student_id, employee_id, &loan_id,
                         err, sizeof(err)));

    CHECK(sb_init(&serialized));
    CHECK(json_serialize_library(&lib, &serialized, err, sizeof(err)));
    CHECK(strstr(serialized.data, "\\\"de\\\"") != NULL);
    CHECK(strstr(serialized.data, "\\\\tomo") != NULL);
    CHECK(strstr(serialized.data, "\\n") != NULL);
    CHECK(strstr(serialized.data, "Cien años") != NULL);

    library_init(&loaded);
    CHECK(json_parse_library(serialized.data, serialized.len, &loaded,
                             err, sizeof(err)));
    CHECK_INT(loaded.book_count, 1);
    CHECK_INT(loaded.student_count, 1);
    CHECK_INT(loaded.employee_count, 1);
    CHECK_INT(loaded.loan_count, 1);
    CHECK_STR(loaded.books[0].title, book_input.title);
    CHECK_STR(loaded.students[0].last_name, "Pérez");
    CHECK_STR(loaded.employees[0].position, "Bibliotecario");
    CHECK_INT(loaded.books[0].available_copies, 1);
    CHECK_INT(loaded.loans[0].id, 1);
    CHECK(!loaded.loans[0].returned);

    /* Una carga invalida no reemplaza la biblioteca en memoria. */
    CHECK(!json_parse_library("{\"version\":1,", 12, &loaded,
                              err, sizeof(err)));
    CHECK_INT(loaded.book_count, 1);
    CHECK(!json_parse_library(future_version, strlen(future_version), &loaded,
                              err, sizeof(err)));
    CHECK(strstr(err, "mas reciente") != NULL);
    CHECK_INT(loaded.book_count, 1);
    CHECK(!json_parse_library(duplicate_ids, strlen(duplicate_ids), &loaded,
                              err, sizeof(err)));
    CHECK(strstr(err, "duplicado") != NULL);
    CHECK_INT(loaded.book_count, 1);
    CHECK(!json_parse_library(orphan_loan, strlen(orphan_loan), &loaded,
                              err, sizeof(err)));
    CHECK(strstr(err, "inexistente") != NULL);
    CHECK_INT(loaded.book_count, 1);
    CHECK(!json_parse_library("{\"version\":1,\"version\":1}",
                              strlen("{\"version\":1,\"version\":1}"),
                              &loaded, err, sizeof(err)));
    CHECK(strstr(err, "duplicada") != NULL);

    /* Guardado inicial, respaldo y recarga. */
    CHECK(json_save_library(&lib, main_path, err, sizeof(err)));
    CHECK(file_exists(main_path));
    CHECK(!file_exists(backup_path));
    book_input = (BookInput){
        "Segundo libro", "Otro autor", "ISBN-2", "Ensayo", 2020, 1
    };
    CHECK(db_add_book(&lib, &book_input, &book_id, err, sizeof(err)));
    CHECK(json_save_library(&lib, main_path, err, sizeof(err)));
    CHECK(file_exists(backup_path));
    library_init(&backup);
    CHECK(json_load_library(backup_path, &backup, err, sizeof(err)));
    CHECK_INT(backup.book_count, 1);
    library_free(&backup);
    library_init(&loaded);
    CHECK(json_load_library(main_path, &loaded, err, sizeof(err)));
    CHECK_INT(loaded.book_count, 2);
    CHECK_INT(loaded.loan_count, 1);

    CHECK(!json_save_library(&lib, "tests/no_existe_dir/biblioteca.json",
                             err, sizeof(err)));
    CHECK(file_exists(main_path));
    CHECK(json_load_library(main_path, &loaded, err, sizeof(err)));
    CHECK_INT(loaded.book_count, 2);

    library_free(&loaded);
    sb_free(&serialized);
    library_free(&lib);
    remove_file(main_path);
    remove_file(backup_path);
    remove_file(temp_path);
}

static void test_json_example(void)
{
    Library lib;
    Date today;
    char err[DB_ERROR_SIZE];
    LoanStatus expected;

    library_init(&lib);
    CHECK(json_load_library("datos_ejemplo.json", &lib, err, sizeof(err)));
    CHECK_INT(lib.book_count, 4);
    CHECK_INT(lib.student_count, 3);
    CHECK_INT(lib.employee_count, 2);
    CHECK_INT(lib.loan_count, 3);
    CHECK_INT(lib.loan_days, 14);
    CHECK_INT(lib.books[0].available_copies, 2);
    CHECK_INT(lib.books[1].available_copies, 1);
    CHECK_INT(lib.books[2].available_copies, 1);
    CHECK_INT(lib.books[3].available_copies, 1);
    CHECK(!lib.books[3].active);
    CHECK(!lib.students[2].active);
    CHECK(!lib.employees[1].active);

    today = date_today();
    expected = date_compare(today, lib.loans[0].due_date) > 0
                   ? LOAN_OVERDUE
                   : LOAN_ACTIVE;
    CHECK_INT(db_loan_status(&lib.loans[0]), expected);
    CHECK_INT(db_loan_status(&lib.loans[1]), LOAN_OVERDUE);
    CHECK_INT(db_loan_status(&lib.loans[2]), LOAN_RETURNED);
    CHECK_INT(db_loans_for_book(&lib, 4), 1);
    CHECK_INT(db_loans_for_student(&lib, 3), 1);

    library_free(&lib);
}

static void test_dates(void)
{
    Date date;
    Date result;
    char formatted[11];

    CHECK(date_is_valid((Date){2024, 2, 29}));
    CHECK(!date_is_valid((Date){2023, 2, 29}));
    CHECK(!date_is_valid((Date){2026, 2, 30}));
    CHECK(!date_is_valid((Date){2026, 13, 1}));
    CHECK(!date_is_valid((Date){2026, 0, 1}));
    CHECK(!date_is_valid((Date){2026, 4, 31}));
    CHECK(date_is_valid((Date){2026, 4, 30}));

    CHECK(date_parse("2026-12-07", &date));
    CHECK_INT(date.year, 2026);
    CHECK_INT(date.month, 12);
    CHECK_INT(date.day, 7);
    CHECK(!date_parse("2026-02-30", &date));
    CHECK(!date_parse("2026-2-7", &date));
    CHECK(!date_parse("07/12/2026", &date));
    CHECK(!date_parse("2026-12-07x", &date));

    date_format((Date){2026, 12, 7}, formatted);
    CHECK_STR(formatted, "2026-12-07");

    result = date_add_days((Date){2024, 2, 28}, 1);
    CHECK_INT(result.year, 2024);
    CHECK_INT(result.month, 2);
    CHECK_INT(result.day, 29);
    result = date_add_days((Date){2024, 2, 28}, 2);
    CHECK_INT(result.month, 3);
    CHECK_INT(result.day, 1);
    result = date_add_days((Date){2025, 12, 31}, 1);
    CHECK_INT(result.year, 2026);
    CHECK_INT(result.month, 1);
    CHECK_INT(result.day, 1);
    result = date_add_days((Date){2024, 2, 29}, 365);
    CHECK_INT(result.year, 2025);
    CHECK_INT(result.month, 2);
    CHECK_INT(result.day, 28);

    CHECK_INT(date_diff_days((Date){2026, 1, 1}, (Date){2025, 12, 31}), 1);
    CHECK_INT(date_diff_days((Date){2024, 3, 1}, (Date){2024, 2, 28}), 2);
    CHECK_INT(date_diff_days((Date){2025, 1, 1}, (Date){2026, 1, 1}), -365);

    CHECK(date_compare((Date){2026, 1, 1}, (Date){2026, 1, 2}) < 0);
    CHECK(date_compare((Date){2026, 2, 1}, (Date){2026, 1, 31}) > 0);
    CHECK_INT(date_compare((Date){2026, 1, 1}, (Date){2026, 1, 1}), 0);

    CHECK(date_is_valid(date_today()));
}

int main(void)
{
    printf("Ejecutando pruebas de la biblioteca...\n");
    test_util();
    test_dates();
    test_db_entities();
    test_db_loans();
    test_json_parser();
    test_json_persistence();
    test_json_example();

    printf("\nComprobaciones: %d, fallos: %d\n", checks, failures);
    if (failures == 0) {
        printf("Todas las pruebas pasaron.\n");
        return 0;
    }
    printf("Hay pruebas fallidas.\n");
    return 1;
}
