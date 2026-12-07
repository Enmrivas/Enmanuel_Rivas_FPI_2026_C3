#ifndef BIBLIOTECA_UTIL_H
#define BIBLIOTECA_UTIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} StrBuf;

void *xmalloc(size_t size);
void *xcalloc(size_t count, size_t size);
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *s);
char *xstrndup(const char *s, size_t n);
char *xstrdup_trim(const char *s);
void xfree(void *ptr);

char *str_trim(char *s);
bool str_empty(const char *s);
bool parse_int(const char *s, int *out);
bool parse_long(const char *s, long *out);

int utf8_decode(const char *s, uint32_t *cp);
int utf8_encode(uint32_t cp, char out[4]);
size_t utf8_strlen(const char *s);
const char *utf8_next(const char *s);
const char *utf8_prev(const char *start, const char *cur);
bool utf8_valid(const char *s);
void utf8_copy(char *dst, size_t dst_size, const char *src, size_t max_chars);
uint32_t utf8_fold(uint32_t cp);
bool str_contains_fold(const char *haystack, const char *needle);
bool str_ieq_fold(const char *a, const char *b);

bool sb_init(StrBuf *sb);
void sb_free(StrBuf *sb);
bool sb_reserve(StrBuf *sb, size_t extra);
bool sb_append_n(StrBuf *sb, const char *s, size_t n);
bool sb_append(StrBuf *sb, const char *s);
bool sb_append_char(StrBuf *sb, char c);
bool sb_appendf(StrBuf *sb, const char *fmt, ...);

bool file_exists(const char *path);
bool read_file(const char *path, char **out_data, size_t *out_len,
               char *err, size_t err_size);
bool write_file(const char *path, const char *data, size_t len,
                char *err, size_t err_size);
bool copy_file(const char *src, const char *dst, char *err, size_t err_size);
bool remove_file(const char *path);
bool rename_replace(const char *from, const char *to,
                    char *err, size_t err_size);
void format_error(char *err, size_t err_size, const char *fmt, ...);

#endif
