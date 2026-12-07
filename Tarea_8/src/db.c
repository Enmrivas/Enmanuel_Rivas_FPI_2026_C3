#include "db.h"

#include "util.h"

#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool set_error(char *err, size_t err_size, const char *fmt, ...)
{
    va_list args;

    if (err != NULL && err_size > 0) {
        va_start(args, fmt);
        vsnprintf(err, err_size, fmt, args);
        va_end(args);
        err[err_size - 1] = '\0';
    }
    return false;
}

static size_t next_capacity(size_t capacity)
{
    if (capacity == 0) {
        return 4;
    }
    if (capacity > SIZE_MAX / 2) {
        fputs("Error fatal: capacidad demasiado grande.\n", stderr);
        exit(EXIT_FAILURE);
    }
    return capacity * 2;
}

void library_init(Library *lib)
{
    if (lib == NULL) {
        return;
    }
    memset(lib, 0, sizeof(*lib));
    lib->next_book_id = 1;
    lib->next_student_id = 1;
    lib->next_employee_id = 1;
    lib->next_loan_id = 1;
    lib->loan_days = DEFAULT_LOAN_DAYS;
}

void library_free(Library *lib)
{
    size_t i;

    if (lib == NULL) {
        return;
    }
    for (i = 0; i < lib->book_count; i++) {
        xfree(lib->books[i].title);
        xfree(lib->books[i].author);
        xfree(lib->books[i].isbn);
        xfree(lib->books[i].category);
    }
    for (i = 0; i < lib->student_count; i++) {
        xfree(lib->students[i].matricula);
        xfree(lib->students[i].first_name);
        xfree(lib->students[i].last_name);
        xfree(lib->students[i].career);
        xfree(lib->students[i].email);
        xfree(lib->students[i].phone);
    }
    for (i = 0; i < lib->employee_count; i++) {
        xfree(lib->employees[i].code);
        xfree(lib->employees[i].first_name);
        xfree(lib->employees[i].last_name);
        xfree(lib->employees[i].position);
        xfree(lib->employees[i].email);
        xfree(lib->employees[i].phone);
    }
    xfree(lib->books);
    xfree(lib->students);
    xfree(lib->employees);
    xfree(lib->loans);
    memset(lib, 0, sizeof(*lib));
}

void library_recompute_next_ids(Library *lib)
{
    int max_id;
    size_t i;

    if (lib == NULL) {
        return;
    }
    max_id = 0;
    for (i = 0; i < lib->book_count; i++) {
        if (lib->books[i].id > max_id) {
            max_id = lib->books[i].id;
        }
    }
    lib->next_book_id = max_id + 1;

    max_id = 0;
    for (i = 0; i < lib->student_count; i++) {
        if (lib->students[i].id > max_id) {
            max_id = lib->students[i].id;
        }
    }
    lib->next_student_id = max_id + 1;

    max_id = 0;
    for (i = 0; i < lib->employee_count; i++) {
        if (lib->employees[i].id > max_id) {
            max_id = lib->employees[i].id;
        }
    }
    lib->next_employee_id = max_id + 1;

    max_id = 0;
    for (i = 0; i < lib->loan_count; i++) {
        if (lib->loans[i].id > max_id) {
            max_id = lib->loans[i].id;
        }
    }
    lib->next_loan_id = max_id + 1;
}

Book *library_alloc_book(Library *lib)
{
    Book *book;

    if (lib->book_count == lib->book_capacity) {
        lib->book_capacity = next_capacity(lib->book_capacity);
        lib->books = xrealloc(lib->books,
                              lib->book_capacity * sizeof(Book));
    }
    book = &lib->books[lib->book_count++];
    memset(book, 0, sizeof(*book));
    return book;
}

Student *library_alloc_student(Library *lib)
{
    Student *student;

    if (lib->student_count == lib->student_capacity) {
        lib->student_capacity = next_capacity(lib->student_capacity);
        lib->students = xrealloc(lib->students,
                                 lib->student_capacity * sizeof(Student));
    }
    student = &lib->students[lib->student_count++];
    memset(student, 0, sizeof(*student));
    return student;
}

Employee *library_alloc_employee(Library *lib)
{
    Employee *employee;

    if (lib->employee_count == lib->employee_capacity) {
        lib->employee_capacity = next_capacity(lib->employee_capacity);
        lib->employees = xrealloc(lib->employees,
                                  lib->employee_capacity * sizeof(Employee));
    }
    employee = &lib->employees[lib->employee_count++];
    memset(employee, 0, sizeof(*employee));
    return employee;
}

Loan *library_alloc_loan(Library *lib)
{
    Loan *loan;

    if (lib->loan_count == lib->loan_capacity) {
        lib->loan_capacity = next_capacity(lib->loan_capacity);
        lib->loans = xrealloc(lib->loans,
                              lib->loan_capacity * sizeof(Loan));
    }
    loan = &lib->loans[lib->loan_count++];
    memset(loan, 0, sizeof(*loan));
    return loan;
}

Book *db_find_book(Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->book_count; i++) {
        if (lib->books[i].id == id) {
            return &lib->books[i];
        }
    }
    return NULL;
}

const Book *db_find_book_const(const Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->book_count; i++) {
        if (lib->books[i].id == id) {
            return &lib->books[i];
        }
    }
    return NULL;
}

Student *db_find_student(Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->student_count; i++) {
        if (lib->students[i].id == id) {
            return &lib->students[i];
        }
    }
    return NULL;
}

const Student *db_find_student_const(const Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->student_count; i++) {
        if (lib->students[i].id == id) {
            return &lib->students[i];
        }
    }
    return NULL;
}

Employee *db_find_employee(Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->employee_count; i++) {
        if (lib->employees[i].id == id) {
            return &lib->employees[i];
        }
    }
    return NULL;
}

const Employee *db_find_employee_const(const Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->employee_count; i++) {
        if (lib->employees[i].id == id) {
            return &lib->employees[i];
        }
    }
    return NULL;
}

Loan *db_find_loan(Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (lib->loans[i].id == id) {
            return &lib->loans[i];
        }
    }
    return NULL;
}

const Loan *db_find_loan_const(const Library *lib, int id)
{
    size_t i;

    if (lib == NULL) {
        return NULL;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (lib->loans[i].id == id) {
            return &lib->loans[i];
        }
    }
    return NULL;
}

int db_active_loans_for_book(const Library *lib, int book_id)
{
    int count = 0;
    size_t i;

    if (lib == NULL) {
        return 0;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (!lib->loans[i].returned && lib->loans[i].book_id == book_id) {
            count++;
        }
    }
    return count;
}

int db_active_loans_for_student(const Library *lib, int student_id)
{
    int count = 0;
    size_t i;

    if (lib == NULL) {
        return 0;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (!lib->loans[i].returned && lib->loans[i].student_id == student_id) {
            count++;
        }
    }
    return count;
}

int db_active_loans_for_employee(const Library *lib, int employee_id)
{
    int count = 0;
    size_t i;

    if (lib == NULL) {
        return 0;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (!lib->loans[i].returned && lib->loans[i].employee_id == employee_id) {
            count++;
        }
    }
    return count;
}

int db_loans_for_book(const Library *lib, int book_id)
{
    int count = 0;
    size_t i;

    if (lib == NULL) {
        return 0;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (lib->loans[i].book_id == book_id) {
            count++;
        }
    }
    return count;
}

int db_loans_for_student(const Library *lib, int student_id)
{
    int count = 0;
    size_t i;

    if (lib == NULL) {
        return 0;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (lib->loans[i].student_id == student_id) {
            count++;
        }
    }
    return count;
}

int db_loans_for_employee(const Library *lib, int employee_id)
{
    int count = 0;
    size_t i;

    if (lib == NULL) {
        return 0;
    }
    for (i = 0; i < lib->loan_count; i++) {
        if (lib->loans[i].employee_id == employee_id) {
            count++;
        }
    }
    return count;
}

void db_recalculate_availability(Library *lib)
{
    size_t i;

    if (lib == NULL) {
        return;
    }
    for (i = 0; i < lib->book_count; i++) {
        int active = db_active_loans_for_book(lib, lib->books[i].id);
        int available = lib->books[i].total_copies - active;
        lib->books[i].available_copies = available < 0 ? 0 : available;
    }
}

LoanStatus db_loan_status(const Loan *loan)
{
    Date today;

    if (loan == NULL) {
        return LOAN_ACTIVE;
    }
    if (loan->returned) {
        return LOAN_RETURNED;
    }
    today = date_today();
    if (date_compare(today, loan->due_date) > 0) {
        return LOAN_OVERDUE;
    }
    return LOAN_ACTIVE;
}

const char *db_loan_status_label(LoanStatus status)
{
    switch (status) {
        case LOAN_ACTIVE:
            return "Activo";
        case LOAN_OVERDUE:
            return "Vencido";
        case LOAN_RETURNED:
            return "Devuelto";
        default:
            return "?";
    }
}

int db_loan_late_days(const Loan *loan)
{
    Date today;
    int days;

    if (loan == NULL) {
        return 0;
    }
    if (loan->returned) {
        days = date_diff_days(loan->return_date, loan->due_date);
        return days > 0 ? days : 0;
    }
    today = date_today();
    days = date_diff_days(today, loan->due_date);
    return days > 0 ? days : 0;
}

bool db_loan_matches_filter(const Library *lib, const Loan *loan,
                            const LoanFilter *filter)
{
    LoanStatus status;

    (void)lib;
    if (loan == NULL || filter == NULL) {
        return false;
    }
    if (filter->student_id != 0 && loan->student_id != filter->student_id) {
        return false;
    }
    if (filter->book_id != 0 && loan->book_id != filter->book_id) {
        return false;
    }
    if (filter->employee_id != 0 && loan->employee_id != filter->employee_id) {
        return false;
    }
    status = db_loan_status(loan);
    switch (filter->status) {
        case LOAN_FILTER_ALL:
            return true;
        case LOAN_FILTER_ACTIVE:
            return !loan->returned;
        case LOAN_FILTER_OVERDUE:
            return status == LOAN_OVERDUE;
        case LOAN_FILTER_RETURNED:
            return status == LOAN_RETURNED;
        default:
            return true;
    }
}

static char *dup_field(const char *value, const char *name, size_t max_len,
                       bool required, char *err, size_t err_size)
{
    char *copy = xstrdup_trim(value != NULL ? value : "");

    if (required && copy[0] == '\0') {
        set_error(err, err_size, "El campo %s es obligatorio.", name);
        xfree(copy);
        return NULL;
    }
    if (utf8_strlen(copy) > max_len) {
        set_error(err, err_size, "El campo %s no puede superar %zu caracteres.",
                  name, max_len);
        xfree(copy);
        return NULL;
    }
    if (!utf8_valid(copy)) {
        set_error(err, err_size, "El campo %s contiene texto no valido.", name);
        xfree(copy);
        return NULL;
    }
    return copy;
}

static bool valid_email(const char *email)
{
    const char *at;
    const char *dot;
    size_t len;

    if (email == NULL || email[0] == '\0') {
        return true;
    }
    if (strchr(email, ' ') != NULL) {
        return false;
    }
    at = strchr(email, '@');
    if (at == NULL || at == email) {
        return false;
    }
    if (strchr(at + 1, '@') != NULL) {
        return false;
    }
    if (at[1] == '\0' || at[1] == '.') {
        return false;
    }
    dot = strchr(at + 1, '.');
    if (dot == NULL || dot[1] == '\0') {
        return false;
    }
    len = strlen(at + 1);
    if (len > 0 && at[1 + len - 1] == '.') {
        return false;
    }
    return true;
}

static bool book_isbn_conflict(const Library *lib, const char *isbn,
                               int ignore_id, char *err, size_t err_size)
{
    size_t i;

    if (isbn == NULL || isbn[0] == '\0') {
        return false;
    }
    for (i = 0; i < lib->book_count; i++) {
        const Book *book = &lib->books[i];
        if (book->active && book->id != ignore_id &&
            str_ieq_fold(book->isbn, isbn)) {
            set_error(err, err_size,
                      "El ISBN ya pertenece al libro #%d (%s).",
                      book->id, book->title);
            return true;
        }
    }
    return false;
}

static bool student_matricula_conflict(const Library *lib, const char *matricula,
                                       int ignore_id, char *err, size_t err_size)
{
    size_t i;

    for (i = 0; i < lib->student_count; i++) {
        const Student *student = &lib->students[i];
        if (student->id != ignore_id &&
            str_ieq_fold(student->matricula, matricula)) {
            set_error(err, err_size,
                      "La matricula ya pertenece al estudiante #%d (%s %s).",
                      student->id, student->first_name, student->last_name);
            return true;
        }
    }
    return false;
}

static bool employee_code_conflict(const Library *lib, const char *code,
                                   int ignore_id, char *err, size_t err_size)
{
    size_t i;

    for (i = 0; i < lib->employee_count; i++) {
        const Employee *employee = &lib->employees[i];
        if (employee->id != ignore_id &&
            str_ieq_fold(employee->code, code)) {
            set_error(err, err_size,
                      "El codigo ya pertenece al empleado #%d (%s %s).",
                      employee->id, employee->first_name, employee->last_name);
            return true;
        }
    }
    return false;
}

static bool valid_book_year(int year, char *err, size_t err_size)
{
    int current = date_current_year();

    if (year < 1000 || year > current) {
        return set_error(err, err_size,
                         "El anio debe estar entre 1000 y %d.", current);
    }
    return true;
}

bool db_add_book(Library *lib, const BookInput *input, int *out_id,
                 char *err, size_t err_size)
{
    char *title = NULL;
    char *author = NULL;
    char *isbn = NULL;
    char *category = NULL;
    Book *book;
    int id;

    if (lib == NULL || input == NULL) {
        return set_error(err, err_size, "Datos de libro invalidos.");
    }
    title = dup_field(input->title, "titulo", BOOK_TITLE_MAX, true, err, err_size);
    if (title == NULL) goto fail;
    author = dup_field(input->author, "autor", BOOK_AUTHOR_MAX, true, err, err_size);
    if (author == NULL) goto fail;
    isbn = dup_field(input->isbn, "ISBN", BOOK_ISBN_MAX, false, err, err_size);
    if (isbn == NULL) goto fail;
    category = dup_field(input->category, "categoria", BOOK_CATEGORY_MAX, false,
                         err, err_size);
    if (category == NULL) goto fail;
    if (!valid_book_year(input->year, err, err_size)) goto fail;
    if (input->total_copies < 1) {
        set_error(err, err_size, "La cantidad de ejemplares debe ser mayor que cero.");
        goto fail;
    }
    if (book_isbn_conflict(lib, isbn, 0, err, err_size)) goto fail;

    id = lib->next_book_id++;
    book = library_alloc_book(lib);
    book->id = id;
    book->title = title;
    book->author = author;
    book->isbn = isbn;
    book->category = category;
    book->year = input->year;
    book->total_copies = input->total_copies;
    book->available_copies = input->total_copies;
    book->active = true;
    if (out_id != NULL) {
        *out_id = id;
    }
    return true;

fail:
    xfree(title);
    xfree(author);
    xfree(isbn);
    xfree(category);
    return false;
}

bool db_update_book(Library *lib, int id, const BookInput *input,
                    char *err, size_t err_size)
{
    Book *book;
    char *title = NULL;
    char *author = NULL;
    char *isbn = NULL;
    char *category = NULL;
    int active;

    if (lib == NULL || input == NULL) {
        return set_error(err, err_size, "Datos de libro invalidos.");
    }
    book = db_find_book(lib, id);
    if (book == NULL || !book->active) {
        return set_error(err, err_size, "Libro no encontrado o inactivo.");
    }
    title = dup_field(input->title, "titulo", BOOK_TITLE_MAX, true, err, err_size);
    if (title == NULL) goto fail;
    author = dup_field(input->author, "autor", BOOK_AUTHOR_MAX, true, err, err_size);
    if (author == NULL) goto fail;
    isbn = dup_field(input->isbn, "ISBN", BOOK_ISBN_MAX, false, err, err_size);
    if (isbn == NULL) goto fail;
    category = dup_field(input->category, "categoria", BOOK_CATEGORY_MAX, false,
                         err, err_size);
    if (category == NULL) goto fail;
    if (!valid_book_year(input->year, err, err_size)) goto fail;
    if (input->total_copies < 1) {
        set_error(err, err_size, "La cantidad de ejemplares debe ser mayor que cero.");
        goto fail;
    }
    if (book_isbn_conflict(lib, isbn, id, err, err_size)) goto fail;
    active = db_active_loans_for_book(lib, id);
    if (input->total_copies < active) {
        set_error(err, err_size,
                  "No se puede reducir a %d ejemplares: hay %d prestados.",
                  input->total_copies, active);
        goto fail;
    }

    xfree(book->title);
    xfree(book->author);
    xfree(book->isbn);
    xfree(book->category);
    book->title = title;
    book->author = author;
    book->isbn = isbn;
    book->category = category;
    book->year = input->year;
    book->total_copies = input->total_copies;
    book->available_copies = input->total_copies - active;
    return true;

fail:
    xfree(title);
    xfree(author);
    xfree(isbn);
    xfree(category);
    return false;
}

bool db_deactivate_book(Library *lib, int id, char *err, size_t err_size)
{
    Book *book;
    int active;

    if (lib == NULL) {
        return set_error(err, err_size, "Biblioteca invalida.");
    }
    book = db_find_book(lib, id);
    if (book == NULL || !book->active) {
        return set_error(err, err_size, "Libro no encontrado o ya inactivo.");
    }
    active = db_active_loans_for_book(lib, id);
    if (active > 0) {
        return set_error(err, err_size,
                         "No se puede dar de baja: el libro tiene %d prestamo(s) activo(s).",
                         active);
    }
    book->active = false;
    book->available_copies = book->total_copies;
    return true;
}

bool db_add_student(Library *lib, const StudentInput *input, int *out_id,
                    char *err, size_t err_size)
{
    char *matricula = NULL;
    char *first_name = NULL;
    char *last_name = NULL;
    char *career = NULL;
    char *email = NULL;
    char *phone = NULL;
    Student *student;
    int id;

    if (lib == NULL || input == NULL) {
        return set_error(err, err_size, "Datos de estudiante invalidos.");
    }
    matricula = dup_field(input->matricula, "matricula",
                          STUDENT_MATRICULA_MAX, true, err, err_size);
    if (matricula == NULL) goto fail;
    first_name = dup_field(input->first_name, "nombre",
                           PERSON_NAME_MAX, true, err, err_size);
    if (first_name == NULL) goto fail;
    last_name = dup_field(input->last_name, "apellido",
                          PERSON_NAME_MAX, true, err, err_size);
    if (last_name == NULL) goto fail;
    career = dup_field(input->career, "carrera",
                       STUDENT_CAREER_MAX, true, err, err_size);
    if (career == NULL) goto fail;
    email = dup_field(input->email, "correo", EMAIL_MAX, false, err, err_size);
    if (email == NULL) goto fail;
    phone = dup_field(input->phone, "telefono", PHONE_MAX, false, err, err_size);
    if (phone == NULL) goto fail;
    if (!valid_email(email)) {
        set_error(err, err_size,
                  "El correo no tiene un formato valido (ejemplo: nombre@dominio.com).");
        goto fail;
    }
    if (student_matricula_conflict(lib, matricula, 0, err, err_size)) goto fail;

    id = lib->next_student_id++;
    student = library_alloc_student(lib);
    student->id = id;
    student->matricula = matricula;
    student->first_name = first_name;
    student->last_name = last_name;
    student->career = career;
    student->email = email;
    student->phone = phone;
    student->active = true;
    if (out_id != NULL) {
        *out_id = id;
    }
    return true;

fail:
    xfree(matricula);
    xfree(first_name);
    xfree(last_name);
    xfree(career);
    xfree(email);
    xfree(phone);
    return false;
}

bool db_update_student(Library *lib, int id, const StudentInput *input,
                       char *err, size_t err_size)
{
    Student *student;
    char *matricula = NULL;
    char *first_name = NULL;
    char *last_name = NULL;
    char *career = NULL;
    char *email = NULL;
    char *phone = NULL;

    if (lib == NULL || input == NULL) {
        return set_error(err, err_size, "Datos de estudiante invalidos.");
    }
    student = db_find_student(lib, id);
    if (student == NULL || !student->active) {
        return set_error(err, err_size, "Estudiante no encontrado o inactivo.");
    }
    matricula = dup_field(input->matricula, "matricula",
                          STUDENT_MATRICULA_MAX, true, err, err_size);
    if (matricula == NULL) goto fail;
    first_name = dup_field(input->first_name, "nombre",
                           PERSON_NAME_MAX, true, err, err_size);
    if (first_name == NULL) goto fail;
    last_name = dup_field(input->last_name, "apellido",
                          PERSON_NAME_MAX, true, err, err_size);
    if (last_name == NULL) goto fail;
    career = dup_field(input->career, "carrera",
                       STUDENT_CAREER_MAX, true, err, err_size);
    if (career == NULL) goto fail;
    email = dup_field(input->email, "correo", EMAIL_MAX, false, err, err_size);
    if (email == NULL) goto fail;
    phone = dup_field(input->phone, "telefono", PHONE_MAX, false, err, err_size);
    if (phone == NULL) goto fail;
    if (!valid_email(email)) {
        set_error(err, err_size,
                  "El correo no tiene un formato valido (ejemplo: nombre@dominio.com).");
        goto fail;
    }
    if (student_matricula_conflict(lib, matricula, id, err, err_size)) goto fail;

    xfree(student->matricula);
    xfree(student->first_name);
    xfree(student->last_name);
    xfree(student->career);
    xfree(student->email);
    xfree(student->phone);
    student->matricula = matricula;
    student->first_name = first_name;
    student->last_name = last_name;
    student->career = career;
    student->email = email;
    student->phone = phone;
    return true;

fail:
    xfree(matricula);
    xfree(first_name);
    xfree(last_name);
    xfree(career);
    xfree(email);
    xfree(phone);
    return false;
}

bool db_deactivate_student(Library *lib, int id, char *err, size_t err_size)
{
    Student *student;
    int active;

    if (lib == NULL) {
        return set_error(err, err_size, "Biblioteca invalida.");
    }
    student = db_find_student(lib, id);
    if (student == NULL || !student->active) {
        return set_error(err, err_size, "Estudiante no encontrado o ya inactivo.");
    }
    active = db_active_loans_for_student(lib, id);
    if (active > 0) {
        return set_error(err, err_size,
                         "No se puede dar de baja: el estudiante tiene %d prestamo(s) activo(s).",
                         active);
    }
    student->active = false;
    return true;
}

bool db_add_employee(Library *lib, const EmployeeInput *input, int *out_id,
                     char *err, size_t err_size)
{
    char *code = NULL;
    char *first_name = NULL;
    char *last_name = NULL;
    char *position = NULL;
    char *email = NULL;
    char *phone = NULL;
    Employee *employee;
    int id;

    if (lib == NULL || input == NULL) {
        return set_error(err, err_size, "Datos de empleado invalidos.");
    }
    code = dup_field(input->code, "codigo", EMPLOYEE_CODE_MAX, true, err, err_size);
    if (code == NULL) goto fail;
    first_name = dup_field(input->first_name, "nombre",
                           PERSON_NAME_MAX, true, err, err_size);
    if (first_name == NULL) goto fail;
    last_name = dup_field(input->last_name, "apellido",
                          PERSON_NAME_MAX, true, err, err_size);
    if (last_name == NULL) goto fail;
    position = dup_field(input->position, "cargo",
                         EMPLOYEE_POSITION_MAX, true, err, err_size);
    if (position == NULL) goto fail;
    email = dup_field(input->email, "correo", EMAIL_MAX, false, err, err_size);
    if (email == NULL) goto fail;
    phone = dup_field(input->phone, "telefono", PHONE_MAX, false, err, err_size);
    if (phone == NULL) goto fail;
    if (!valid_email(email)) {
        set_error(err, err_size,
                  "El correo no tiene un formato valido (ejemplo: nombre@dominio.com).");
        goto fail;
    }
    if (employee_code_conflict(lib, code, 0, err, err_size)) goto fail;

    id = lib->next_employee_id++;
    employee = library_alloc_employee(lib);
    employee->id = id;
    employee->code = code;
    employee->first_name = first_name;
    employee->last_name = last_name;
    employee->position = position;
    employee->email = email;
    employee->phone = phone;
    employee->active = true;
    if (out_id != NULL) {
        *out_id = id;
    }
    return true;

fail:
    xfree(code);
    xfree(first_name);
    xfree(last_name);
    xfree(position);
    xfree(email);
    xfree(phone);
    return false;
}

bool db_update_employee(Library *lib, int id, const EmployeeInput *input,
                        char *err, size_t err_size)
{
    Employee *employee;
    char *code = NULL;
    char *first_name = NULL;
    char *last_name = NULL;
    char *position = NULL;
    char *email = NULL;
    char *phone = NULL;

    if (lib == NULL || input == NULL) {
        return set_error(err, err_size, "Datos de empleado invalidos.");
    }
    employee = db_find_employee(lib, id);
    if (employee == NULL || !employee->active) {
        return set_error(err, err_size, "Empleado no encontrado o inactivo.");
    }
    code = dup_field(input->code, "codigo", EMPLOYEE_CODE_MAX, true, err, err_size);
    if (code == NULL) goto fail;
    first_name = dup_field(input->first_name, "nombre",
                           PERSON_NAME_MAX, true, err, err_size);
    if (first_name == NULL) goto fail;
    last_name = dup_field(input->last_name, "apellido",
                          PERSON_NAME_MAX, true, err, err_size);
    if (last_name == NULL) goto fail;
    position = dup_field(input->position, "cargo",
                         EMPLOYEE_POSITION_MAX, true, err, err_size);
    if (position == NULL) goto fail;
    email = dup_field(input->email, "correo", EMAIL_MAX, false, err, err_size);
    if (email == NULL) goto fail;
    phone = dup_field(input->phone, "telefono", PHONE_MAX, false, err, err_size);
    if (phone == NULL) goto fail;
    if (!valid_email(email)) {
        set_error(err, err_size,
                  "El correo no tiene un formato valido (ejemplo: nombre@dominio.com).");
        goto fail;
    }
    if (employee_code_conflict(lib, code, id, err, err_size)) goto fail;

    xfree(employee->code);
    xfree(employee->first_name);
    xfree(employee->last_name);
    xfree(employee->position);
    xfree(employee->email);
    xfree(employee->phone);
    employee->code = code;
    employee->first_name = first_name;
    employee->last_name = last_name;
    employee->position = position;
    employee->email = email;
    employee->phone = phone;
    return true;

fail:
    xfree(code);
    xfree(first_name);
    xfree(last_name);
    xfree(position);
    xfree(email);
    xfree(phone);
    return false;
}

bool db_deactivate_employee(Library *lib, int id, char *err, size_t err_size)
{
    Employee *employee;

    if (lib == NULL) {
        return set_error(err, err_size, "Biblioteca invalida.");
    }
    employee = db_find_employee(lib, id);
    if (employee == NULL || !employee->active) {
        return set_error(err, err_size, "Empleado no encontrado o ya inactivo.");
    }
    employee->active = false;
    return true;
}

bool db_create_loan(Library *lib, int book_id, int student_id, int employee_id,
                    int *out_id, char *err, size_t err_size)
{
    Book *book;
    Student *student;
    Employee *employee;
    Loan *loan;
    Date today;
    Date due;
    int active;
    int id;
    size_t i;

    if (lib == NULL) {
        return set_error(err, err_size, "Biblioteca invalida.");
    }
    book = db_find_book(lib, book_id);
    if (book == NULL || !book->active) {
        return set_error(err, err_size, "El libro no existe o esta inactivo.");
    }
    student = db_find_student(lib, student_id);
    if (student == NULL || !student->active) {
        return set_error(err, err_size, "El estudiante no existe o esta inactivo.");
    }
    employee = db_find_employee(lib, employee_id);
    if (employee == NULL || !employee->active) {
        return set_error(err, err_size, "El empleado no existe o esta inactivo.");
    }
    active = db_active_loans_for_book(lib, book_id);
    book->available_copies = book->total_copies - active;
    if (book->available_copies <= 0) {
        return set_error(err, err_size,
                         "No hay ejemplares disponibles de '%s'.", book->title);
    }
    for (i = 0; i < lib->loan_count; i++) {
        const Loan *other = &lib->loans[i];
        if (!other->returned && other->book_id == book_id &&
            other->student_id == student_id) {
            return set_error(err, err_size,
                             "El estudiante ya tiene el prestamo #%d de este libro.",
                             other->id);
        }
    }
    today = date_today();
    if (!date_is_valid(today)) {
        return set_error(err, err_size, "No se pudo obtener la fecha actual.");
    }
    due = date_add_days(today, lib->loan_days);
    if (!date_is_valid(due)) {
        return set_error(err, err_size, "La fecha de vencimiento no es valida.");
    }
    id = lib->next_loan_id++;
    loan = library_alloc_loan(lib);
    loan->id = id;
    loan->book_id = book_id;
    loan->student_id = student_id;
    loan->employee_id = employee_id;
    loan->loan_date = today;
    loan->due_date = due;
    loan->returned = false;
    loan->return_date = (Date){0, 0, 0};
    book->available_copies = book->total_copies - (active + 1);
    if (out_id != NULL) {
        *out_id = id;
    }
    return true;
}

bool db_return_loan(Library *lib, int loan_id, Date return_date,
                    int *out_late_days, char *err, size_t err_size)
{
    Loan *loan;
    Book *book;
    Date today;
    int active;
    int late;

    if (lib == NULL) {
        return set_error(err, err_size, "Biblioteca invalida.");
    }
    loan = db_find_loan(lib, loan_id);
    if (loan == NULL) {
        return set_error(err, err_size, "Prestamo no encontrado.");
    }
    if (loan->returned) {
        char formatted[11];
        date_format(loan->return_date, formatted);
        return set_error(err, err_size,
                         "El prestamo ya fue devuelto el %s.", formatted);
    }
    if (!date_is_valid(return_date)) {
        return set_error(err, err_size, "La fecha de devolucion no es valida.");
    }
    if (date_compare(return_date, loan->loan_date) < 0) {
        return set_error(err, err_size,
                         "La devolucion no puede ser anterior al prestamo.");
    }
    today = date_today();
    if (!date_is_valid(today)) {
        return set_error(err, err_size, "No se pudo obtener la fecha actual.");
    }
    if (date_compare(return_date, today) > 0) {
        return set_error(err, err_size,
                         "La devolucion no puede ser posterior a hoy.");
    }
    loan->returned = true;
    loan->return_date = return_date;
    book = db_find_book(lib, loan->book_id);
    if (book != NULL) {
        active = db_active_loans_for_book(lib, book->id);
        book->available_copies = book->total_copies - active;
        if (book->available_copies > book->total_copies) {
            book->available_copies = book->total_copies;
        }
    }
    late = date_diff_days(return_date, loan->due_date);
    if (late < 0) {
        late = 0;
    }
    if (out_late_days != NULL) {
        *out_late_days = late;
    }
    return true;
}

bool db_set_loan_days(Library *lib, int days, char *err, size_t err_size)
{
    if (lib == NULL) {
        return set_error(err, err_size, "Biblioteca invalida.");
    }
    if (days < MIN_LOAN_DAYS || days > MAX_LOAN_DAYS) {
        return set_error(err, err_size,
                         "El plazo debe estar entre %d y %d dias.",
                         MIN_LOAN_DAYS, MAX_LOAN_DAYS);
    }
    lib->loan_days = days;
    return true;
}

static bool validate_text_value(const char *value, const char *name,
                                size_t max_len, bool required,
                                char *err, size_t err_size)
{
    if (value == NULL) {
        return set_error(err, err_size, "Falta el campo %s.", name);
    }
    if (required && value[0] == '\0') {
        return set_error(err, err_size, "El campo %s esta vacio.", name);
    }
    if (utf8_strlen(value) > max_len) {
        return set_error(err, err_size,
                         "El campo %s supera %zu caracteres.", name, max_len);
    }
    if (!utf8_valid(value)) {
        return set_error(err, err_size,
                         "El campo %s contiene texto no valido.", name);
    }
    return true;
}

static bool validate_book_record(const Book *book, char *err, size_t err_size)
{
    if (book->id <= 0) {
        return set_error(err, err_size, "Un libro tiene id invalido.");
    }
    if (!validate_text_value(book->title, "titulo", BOOK_TITLE_MAX, true,
                             err, err_size)) return false;
    if (!validate_text_value(book->author, "autor", BOOK_AUTHOR_MAX, true,
                             err, err_size)) return false;
    if (!validate_text_value(book->isbn, "ISBN", BOOK_ISBN_MAX, false,
                             err, err_size)) return false;
    if (!validate_text_value(book->category, "categoria", BOOK_CATEGORY_MAX,
                             false, err, err_size)) return false;
    if (book->year < 1000 || book->year > date_current_year()) {
        return set_error(err, err_size,
                         "El libro #%d tiene un anio fuera de rango.", book->id);
    }
    if (book->total_copies < 1) {
        return set_error(err, err_size,
                         "El libro #%d tiene una cantidad de ejemplares invalida.",
                         book->id);
    }
    if (book->available_copies < 0 ||
        book->available_copies > book->total_copies) {
        return set_error(err, err_size,
                         "El libro #%d tiene una disponibilidad incoherente.",
                         book->id);
    }
    return true;
}

static bool validate_student_record(const Student *student,
                                    char *err, size_t err_size)
{
    if (student->id <= 0) {
        return set_error(err, err_size, "Un estudiante tiene id invalido.");
    }
    if (!validate_text_value(student->matricula, "matricula",
                             STUDENT_MATRICULA_MAX, true, err, err_size)) return false;
    if (!validate_text_value(student->first_name, "nombre",
                             PERSON_NAME_MAX, true, err, err_size)) return false;
    if (!validate_text_value(student->last_name, "apellido",
                             PERSON_NAME_MAX, true, err, err_size)) return false;
    if (!validate_text_value(student->career, "carrera",
                             STUDENT_CAREER_MAX, true, err, err_size)) return false;
    if (!validate_text_value(student->email, "correo",
                             EMAIL_MAX, false, err, err_size)) return false;
    if (!validate_text_value(student->phone, "telefono",
                             PHONE_MAX, false, err, err_size)) return false;
    if (!valid_email(student->email)) {
        return set_error(err, err_size,
                         "El estudiante #%d tiene un correo invalido.",
                         student->id);
    }
    return true;
}

static bool validate_employee_record(const Employee *employee,
                                     char *err, size_t err_size)
{
    if (employee->id <= 0) {
        return set_error(err, err_size, "Un empleado tiene id invalido.");
    }
    if (!validate_text_value(employee->code, "codigo",
                             EMPLOYEE_CODE_MAX, true, err, err_size)) return false;
    if (!validate_text_value(employee->first_name, "nombre",
                             PERSON_NAME_MAX, true, err, err_size)) return false;
    if (!validate_text_value(employee->last_name, "apellido",
                             PERSON_NAME_MAX, true, err, err_size)) return false;
    if (!validate_text_value(employee->position, "cargo",
                             EMPLOYEE_POSITION_MAX, true, err, err_size)) return false;
    if (!validate_text_value(employee->email, "correo",
                             EMAIL_MAX, false, err, err_size)) return false;
    if (!validate_text_value(employee->phone, "telefono",
                             PHONE_MAX, false, err, err_size)) return false;
    if (!valid_email(employee->email)) {
        return set_error(err, err_size,
                         "El empleado #%d tiene un correo invalido.",
                         employee->id);
    }
    return true;
}

bool db_validate_integrity(const Library *lib, char *err, size_t err_size)
{
    Date today;
    size_t i;
    size_t j;

    if (lib == NULL) {
        return set_error(err, err_size, "Biblioteca invalida.");
    }
    if (lib->loan_days < MIN_LOAN_DAYS || lib->loan_days > MAX_LOAN_DAYS) {
        return set_error(err, err_size,
                         "El plazo de prestamo debe estar entre %d y %d dias.",
                         MIN_LOAN_DAYS, MAX_LOAN_DAYS);
    }
    today = date_today();
    if (!date_is_valid(today)) {
        return set_error(err, err_size, "No se pudo obtener la fecha actual.");
    }

    for (i = 0; i < lib->book_count; i++) {
        const Book *book = &lib->books[i];
        if (!validate_book_record(book, err, err_size)) return false;
        for (j = 0; j < i; j++) {
            if (lib->books[j].id == book->id) {
                return set_error(err, err_size,
                                 "Identificador de libro duplicado: %d.", book->id);
            }
        }
        if (book->active) {
            for (j = 0; j < i; j++) {
                const Book *other = &lib->books[j];
                if (other->active && book->isbn[0] != '\0' &&
                    str_ieq_fold(other->isbn, book->isbn)) {
                    return set_error(err, err_size,
                                     "ISBN duplicado entre libros activos: %s.",
                                     book->isbn);
                }
            }
        }
    }

    for (i = 0; i < lib->student_count; i++) {
        const Student *student = &lib->students[i];
        if (!validate_student_record(student, err, err_size)) return false;
        for (j = 0; j < i; j++) {
            const Student *other = &lib->students[j];
            if (other->id == student->id) {
                return set_error(err, err_size,
                                 "Identificador de estudiante duplicado: %d.",
                                 student->id);
            }
            if (str_ieq_fold(other->matricula, student->matricula)) {
                return set_error(err, err_size,
                                 "Matricula duplicada: %s.", student->matricula);
            }
        }
    }

    for (i = 0; i < lib->employee_count; i++) {
        const Employee *employee = &lib->employees[i];
        if (!validate_employee_record(employee, err, err_size)) return false;
        for (j = 0; j < i; j++) {
            const Employee *other = &lib->employees[j];
            if (other->id == employee->id) {
                return set_error(err, err_size,
                                 "Identificador de empleado duplicado: %d.",
                                 employee->id);
            }
            if (str_ieq_fold(other->code, employee->code)) {
                return set_error(err, err_size,
                                 "Codigo de empleado duplicado: %s.",
                                 employee->code);
            }
        }
    }

    for (i = 0; i < lib->loan_count; i++) {
        const Loan *loan = &lib->loans[i];
        const Book *book;
        const Student *student;

        if (loan->id <= 0) {
            return set_error(err, err_size, "Un prestamo tiene id invalido.");
        }
        for (j = 0; j < i; j++) {
            if (lib->loans[j].id == loan->id) {
                return set_error(err, err_size,
                                 "Identificador de prestamo duplicado: %d.",
                                 loan->id);
            }
        }
        book = db_find_book_const(lib, loan->book_id);
        student = db_find_student_const(lib, loan->student_id);
        if (book == NULL) {
            return set_error(err, err_size,
                             "El prestamo #%d referencia un libro inexistente (%d).",
                             loan->id, loan->book_id);
        }
        if (student == NULL) {
            return set_error(err, err_size,
                             "El prestamo #%d referencia un estudiante inexistente (%d).",
                             loan->id, loan->student_id);
        }
        if (db_find_employee_const(lib, loan->employee_id) == NULL) {
            return set_error(err, err_size,
                             "El prestamo #%d referencia un empleado inexistente (%d).",
                             loan->id, loan->employee_id);
        }
        if (!date_is_valid(loan->loan_date) || !date_is_valid(loan->due_date)) {
            return set_error(err, err_size,
                             "El prestamo #%d tiene fechas invalidas.", loan->id);
        }
        if (date_compare(loan->due_date, loan->loan_date) <= 0) {
            return set_error(err, err_size,
                             "El prestamo #%d tiene vencimiento no posterior al prestamo.",
                             loan->id);
        }
        if (date_compare(loan->loan_date, today) > 0) {
            return set_error(err, err_size,
                             "El prestamo #%d tiene fecha futura.", loan->id);
        }
        if (!loan->returned) {
            if (!book->active) {
                return set_error(err, err_size,
                                 "El prestamo activo #%d usa un libro inactivo.",
                                 loan->id);
            }
            if (!student->active) {
                return set_error(err, err_size,
                                 "El prestamo activo #%d usa un estudiante inactivo.",
                                 loan->id);
            }
            for (j = 0; j < i; j++) {
                const Loan *other = &lib->loans[j];
                if (!other->returned &&
                    other->book_id == loan->book_id &&
                    other->student_id == loan->student_id) {
                    return set_error(err, err_size,
                                     "El estudiante tiene prestamos activos duplicados del libro %d.",
                                     loan->book_id);
                }
            }
        } else {
            if (!date_is_valid(loan->return_date)) {
                return set_error(err, err_size,
                                 "El prestamo #%d tiene fecha de devolucion invalida.",
                                 loan->id);
            }
            if (date_compare(loan->return_date, loan->loan_date) < 0) {
                return set_error(err, err_size,
                                 "El prestamo #%d se devolvio antes de prestarse.",
                                 loan->id);
            }
            if (date_compare(loan->return_date, today) > 0) {
                return set_error(err, err_size,
                                 "El prestamo #%d tiene devolucion futura.",
                                 loan->id);
            }
        }
    }

    for (i = 0; i < lib->book_count; i++) {
        int active = db_active_loans_for_book(lib, lib->books[i].id);
        int expected = lib->books[i].total_copies - active;
        if (expected < 0) {
            return set_error(err, err_size,
                             "El libro #%d tiene mas prestamos activos que ejemplares.",
                             lib->books[i].id);
        }
        if (lib->books[i].available_copies != expected) {
            return set_error(err, err_size,
                             "La disponibilidad del libro #%d es incoherente.",
                             lib->books[i].id);
        }
    }

    {
        int max_id = 0;
        for (i = 0; i < lib->book_count; i++) {
            if (lib->books[i].id > max_id) max_id = lib->books[i].id;
        }
        if (lib->next_book_id <= max_id) {
            return set_error(err, err_size, "La secuencia de ids de libros es invalida.");
        }
        max_id = 0;
        for (i = 0; i < lib->student_count; i++) {
            if (lib->students[i].id > max_id) max_id = lib->students[i].id;
        }
        if (lib->next_student_id <= max_id) {
            return set_error(err, err_size, "La secuencia de ids de estudiantes es invalida.");
        }
        max_id = 0;
        for (i = 0; i < lib->employee_count; i++) {
            if (lib->employees[i].id > max_id) max_id = lib->employees[i].id;
        }
        if (lib->next_employee_id <= max_id) {
            return set_error(err, err_size, "La secuencia de ids de empleados es invalida.");
        }
        max_id = 0;
        for (i = 0; i < lib->loan_count; i++) {
            if (lib->loans[i].id > max_id) max_id = lib->loans[i].id;
        }
        if (lib->next_loan_id <= max_id) {
            return set_error(err, err_size, "La secuencia de ids de prestamos es invalida.");
        }
    }
    return true;
}
