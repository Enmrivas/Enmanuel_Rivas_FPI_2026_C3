#include "dates.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static bool is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int days_in_month(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return days[month - 1];
}

bool date_is_valid(Date date)
{
    if (date.year < 1 || date.year > 9999) {
        return false;
    }
    if (date.month < 1 || date.month > 12) {
        return false;
    }
    if (date.day < 1 || date.day > days_in_month(date.year, date.month)) {
        return false;
    }
    return true;
}

bool date_parse(const char *text, Date *out)
{
    int year;
    int month;
    int day;
    char extra;

    if (text == NULL || out == NULL) {
        return false;
    }
    if (strlen(text) != 10 || text[4] != '-' || text[7] != '-') {
        return false;
    }
    if (text[0] < '0' || text[0] > '9' ||
        text[1] < '0' || text[1] > '9' ||
        text[2] < '0' || text[2] > '9' ||
        text[3] < '0' || text[3] > '9' ||
        text[5] < '0' || text[5] > '9' ||
        text[6] < '0' || text[6] > '9' ||
        text[8] < '0' || text[8] > '9' ||
        text[9] < '0' || text[9] > '9') {
        return false;
    }
    if (sscanf(text, "%4d-%2d-%2d%c", &year, &month, &day, &extra) != 3) {
        return false;
    }
    out->year = year;
    out->month = month;
    out->day = day;
    return date_is_valid(*out);
}

void date_format(Date date, char out[11])
{
    if (out == NULL) {
        return;
    }
    snprintf(out, 11, "%04d-%02d-%02d", date.year, date.month, date.day);
}

int date_compare(Date a, Date b)
{
    if (a.year != b.year) {
        return a.year < b.year ? -1 : 1;
    }
    if (a.month != b.month) {
        return a.month < b.month ? -1 : 1;
    }
    if (a.day != b.day) {
        return a.day < b.day ? -1 : 1;
    }
    return 0;
}

/* Algoritmo de dias civiles de Howard Hinnant. */
static long long days_from_civil(int year, int month, int day)
{
    int y = year;
    unsigned m = (unsigned)month;
    unsigned d = (unsigned)day;
    int era;
    unsigned yoe;
    unsigned doy;
    unsigned doe;

    y -= m <= 2;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = (unsigned)(y - era * 400);
    doy = (153u * (m + (m > 2 ? (unsigned)-3 : 9u)) + 2u) / 5u + d - 1u;
    doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return (long long)era * 146097LL + (long long)doe - 719468LL;
}

static void civil_from_days(long long z, int *year, int *month, int *day)
{
    long long era;
    unsigned doe;
    unsigned yoe;
    unsigned y;
    unsigned doy;
    unsigned mp;
    unsigned d;
    unsigned m;

    z += 719468LL;
    era = (z >= 0 ? z : z - 146096LL) / 146097LL;
    doe = (unsigned)(z - era * 146097LL);
    yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    y = yoe + (unsigned)era * 400u;
    doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    mp = (5u * doy + 2u) / 153u;
    d = doy - (153u * mp + 2u) / 5u + 1u;
    m = mp + (mp < 10u ? 3u : (unsigned)-9);
    y += (m <= 2u);
    *year = (int)y;
    *month = (int)m;
    *day = (int)d;
}

Date date_add_days(Date date, int days)
{
    long long serial;
    int year;
    int month;
    int day;
    Date result = {0, 0, 0};

    if (!date_is_valid(date)) {
        return result;
    }
    serial = days_from_civil(date.year, date.month, date.day) + (long long)days;
    civil_from_days(serial, &year, &month, &day);
    if (year < 1 || year > 9999) {
        return result;
    }
    result.year = year;
    result.month = month;
    result.day = day;
    if (!date_is_valid(result)) {
        return (Date){0, 0, 0};
    }
    return result;
}

int date_diff_days(Date a, Date b)
{
    long long diff;

    if (!date_is_valid(a) || !date_is_valid(b)) {
        return 0;
    }
    diff = days_from_civil(a.year, a.month, a.day) -
           days_from_civil(b.year, b.month, b.day);
    if (diff > 2147483647LL) {
        return 2147483647;
    }
    if (diff < -2147483647LL) {
        return -2147483647;
    }
    return (int)diff;
}

Date date_today(void)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    Date result = {0, 0, 0};

    if (local == NULL) {
        return result;
    }
    result.year = local->tm_year + 1900;
    result.month = local->tm_mon + 1;
    result.day = local->tm_mday;
    if (!date_is_valid(result)) {
        return (Date){0, 0, 0};
    }
    return result;
}

int date_current_year(void)
{
    Date today = date_today();
    return today.year > 0 ? today.year : 2000;
}
