#ifndef BIBLIOTECA_MODEL_H
#define BIBLIOTECA_MODEL_H

#include "dates.h"

#include <stdbool.h>
#include <stddef.h>

#define BOOK_TITLE_MAX 200
#define BOOK_AUTHOR_MAX 120
#define BOOK_ISBN_MAX 32
#define BOOK_CATEGORY_MAX 60
#define PERSON_NAME_MAX 80
#define STUDENT_MATRICULA_MAX 40
#define STUDENT_CAREER_MAX 80
#define EMPLOYEE_CODE_MAX 40
#define EMPLOYEE_POSITION_MAX 60
#define EMAIL_MAX 120
#define PHONE_MAX 30

#define DEFAULT_LOAN_DAYS 14
#define MIN_LOAN_DAYS 1
#define MAX_LOAN_DAYS 365
#define JSON_SCHEMA_VERSION 1

typedef struct {
    int id;
    char *title;
    char *author;
    char *isbn;
    char *category;
    int year;
    int total_copies;
    int available_copies;
    bool active;
} Book;

typedef struct {
    int id;
    char *matricula;
    char *first_name;
    char *last_name;
    char *career;
    char *email;
    char *phone;
    bool active;
} Student;

typedef struct {
    int id;
    char *code;
    char *first_name;
    char *last_name;
    char *position;
    char *email;
    char *phone;
    bool active;
} Employee;

typedef struct {
    int id;
    int book_id;
    int student_id;
    int employee_id;
    Date loan_date;
    Date due_date;
    bool returned;
    Date return_date;
} Loan;

typedef struct {
    Book *books;
    size_t book_count;
    size_t book_capacity;

    Student *students;
    size_t student_count;
    size_t student_capacity;

    Employee *employees;
    size_t employee_count;
    size_t employee_capacity;

    Loan *loans;
    size_t loan_count;
    size_t loan_capacity;

    int next_book_id;
    int next_student_id;
    int next_employee_id;
    int next_loan_id;
    int loan_days;
} Library;

typedef enum {
    LOAN_ACTIVE,
    LOAN_OVERDUE,
    LOAN_RETURNED
} LoanStatus;

#endif
