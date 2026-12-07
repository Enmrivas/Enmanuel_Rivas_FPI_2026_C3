#ifndef BIBLIOTECA_DATES_H
#define BIBLIOTECA_DATES_H

#include <stdbool.h>

typedef struct {
    int year;
    int month;
    int day;
} Date;

bool date_is_valid(Date date);
bool date_parse(const char *text, Date *out);
void date_format(Date date, char out[11]);
int date_compare(Date a, Date b);
Date date_add_days(Date date, int days);
int date_diff_days(Date a, Date b);
Date date_today(void);
int date_current_year(void);

#endif
