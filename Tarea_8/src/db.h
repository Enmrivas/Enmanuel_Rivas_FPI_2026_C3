#ifndef BIBLIOTECA_DB_H
#define BIBLIOTECA_DB_H

#include "model.h"

#include <stdbool.h>
#include <stddef.h>

#define DB_ERROR_SIZE 256

typedef struct {
    const char *title;
    const char *author;
    const char *isbn;
    const char *category;
    int year;
    int total_copies;
} BookInput;

typedef struct {
    const char *matricula;
    const char *first_name;
    const char *last_name;
    const char *career;
    const char *email;
    const char *phone;
} StudentInput;

typedef struct {
    const char *code;
    const char *first_name;
    const char *last_name;
    const char *position;
    const char *email;
    const char *phone;
} EmployeeInput;

typedef enum {
    LOAN_FILTER_ALL,
    LOAN_FILTER_ACTIVE,
    LOAN_FILTER_OVERDUE,
    LOAN_FILTER_RETURNED
} LoanFilterStatus;

typedef struct {
    LoanFilterStatus status;
    int student_id;
    int book_id;
    int employee_id;
} LoanFilter;

void library_init(Library *lib);
void library_free(Library *lib);
void library_recompute_next_ids(Library *lib);
Book *library_alloc_book(Library *lib);
Student *library_alloc_student(Library *lib);
Employee *library_alloc_employee(Library *lib);
Loan *library_alloc_loan(Library *lib);
void db_recalculate_availability(Library *lib);

Book *db_find_book(Library *lib, int id);
const Book *db_find_book_const(const Library *lib, int id);
Student *db_find_student(Library *lib, int id);
const Student *db_find_student_const(const Library *lib, int id);
Employee *db_find_employee(Library *lib, int id);
const Employee *db_find_employee_const(const Library *lib, int id);
Loan *db_find_loan(Library *lib, int id);
const Loan *db_find_loan_const(const Library *lib, int id);

int db_active_loans_for_book(const Library *lib, int book_id);
int db_active_loans_for_student(const Library *lib, int student_id);
int db_active_loans_for_employee(const Library *lib, int employee_id);
int db_loans_for_book(const Library *lib, int book_id);
int db_loans_for_student(const Library *lib, int student_id);
int db_loans_for_employee(const Library *lib, int employee_id);

LoanStatus db_loan_status(const Loan *loan);
const char *db_loan_status_label(LoanStatus status);
int db_loan_late_days(const Loan *loan);
bool db_loan_matches_filter(const Library *lib, const Loan *loan,
                            const LoanFilter *filter);

bool db_add_book(Library *lib, const BookInput *input, int *out_id,
                 char *err, size_t err_size);
bool db_update_book(Library *lib, int id, const BookInput *input,
                    char *err, size_t err_size);
bool db_deactivate_book(Library *lib, int id, char *err, size_t err_size);

bool db_add_student(Library *lib, const StudentInput *input, int *out_id,
                    char *err, size_t err_size);
bool db_update_student(Library *lib, int id, const StudentInput *input,
                       char *err, size_t err_size);
bool db_deactivate_student(Library *lib, int id, char *err, size_t err_size);

bool db_add_employee(Library *lib, const EmployeeInput *input, int *out_id,
                     char *err, size_t err_size);
bool db_update_employee(Library *lib, int id, const EmployeeInput *input,
                        char *err, size_t err_size);
bool db_deactivate_employee(Library *lib, int id, char *err, size_t err_size);

bool db_create_loan(Library *lib, int book_id, int student_id, int employee_id,
                    int *out_id, char *err, size_t err_size);
bool db_return_loan(Library *lib, int loan_id, Date return_date,
                    int *out_late_days, char *err, size_t err_size);
bool db_set_loan_days(Library *lib, int days, char *err, size_t err_size);

bool db_validate_integrity(const Library *lib, char *err, size_t err_size);

#endif
