#include "util.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#endif

static void out_of_memory(void)
{
    fputs("Error fatal: no hay memoria suficiente.\n", stderr);
    exit(EXIT_FAILURE);
}

void *xmalloc(size_t size)
{
    void *p;

    if (size == 0) {
        size = 1;
    }
    p = malloc(size);
    if (p == NULL) {
        out_of_memory();
    }
    return p;
}

void *xcalloc(size_t count, size_t size)
{
    void *p;

    if (count != 0 && size > SIZE_MAX / count) {
        out_of_memory();
    }
    if (count == 0 || size == 0) {
        count = 1;
        size = 1;
    }
    p = calloc(count, size);
    if (p == NULL) {
        out_of_memory();
    }
    return p;
}

void *xrealloc(void *ptr, size_t size)
{
    void *p;

    if (size == 0) {
        size = 1;
    }
    p = realloc(ptr, size);
    if (p == NULL) {
        out_of_memory();
    }
    return p;
}

char *xstrdup(const char *s)
{
    size_t len;
    char *copy;

    if (s == NULL) {
        s = "";
    }
    len = strlen(s);
    copy = xmalloc(len + 1);
    memcpy(copy, s, len + 1);
    return copy;
}

char *xstrndup(const char *s, size_t n)
{
    size_t len;
    char *copy;

    if (s == NULL) {
        s = "";
    }
    len = strlen(s);
    if (len > n) {
        len = n;
    }
    copy = xmalloc(len + 1);
    memcpy(copy, s, len);
    copy[len] = '\0';
    return copy;
}

char *xstrdup_trim(const char *s)
{
    char *copy = xstrdup(s);
    return str_trim(copy);
}

void xfree(void *ptr)
{
    free(ptr);
}

char *str_trim(char *s)
{
    char *start;
    char *end;

    if (s == NULL) {
        return NULL;
    }
    start = s;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) {
        end--;
    }
    *end = '\0';
    return s;
}

bool str_empty(const char *s)
{
    return s == NULL || *s == '\0';
}

bool parse_long(const char *s, long *out)
{
    const char *p;
    char *end;
    long value;

    if (s == NULL || out == NULL) {
        return false;
    }
    p = s;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p == '\0') {
        return false;
    }
    errno = 0;
    value = strtol(p, &end, 10);
    if (errno == ERANGE) {
        return false;
    }
    while (*end != '\0' && isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0') {
        return false;
    }
    *out = value;
    return true;
}

bool parse_int(const char *s, int *out)
{
    long value;

    if (out == NULL || !parse_long(s, &value)) {
        return false;
    }
    if (value < INT_MIN || value > INT_MAX) {
        return false;
    }
    *out = (int)value;
    return true;
}

int utf8_decode(const char *s, uint32_t *cp)
{
    const unsigned char *p = (const unsigned char *)s;
    uint32_t value;
    int len;
    int i;

    if (s == NULL || cp == NULL) {
        return -1;
    }
    if (p[0] < 0x80) {
        *cp = p[0];
        return 1;
    }
    if ((p[0] & 0xE0) == 0xC0) {
        len = 2;
        value = p[0] & 0x1F;
    } else if ((p[0] & 0xF0) == 0xE0) {
        len = 3;
        value = p[0] & 0x0F;
    } else if ((p[0] & 0xF8) == 0xF0) {
        len = 4;
        value = p[0] & 0x07;
    } else {
        return -1;
    }
    for (i = 1; i < len; i++) {
        if ((p[i] & 0xC0) != 0x80) {
            return -1;
        }
        value = (value << 6) | (p[i] & 0x3F);
    }
    if ((len == 2 && value < 0x80) ||
        (len == 3 && value < 0x800) ||
        (len == 4 && value < 0x10000) ||
        (value >= 0xD800 && value <= 0xDFFF) ||
        value > 0x10FFFF) {
        return -1;
    }
    *cp = value;
    return len;
}

int utf8_encode(uint32_t cp, char out[4])
{
    if (out == NULL || cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF)) {
        return 0;
    }
    if (cp < 0x80) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

size_t utf8_strlen(const char *s)
{
    size_t count = 0;
    const char *p = s;
    uint32_t cp;
    int len;

    while (p != NULL && *p != '\0') {
        len = utf8_decode(p, &cp);
        if (len < 1) {
            len = 1;
        }
        p += len;
        count++;
    }
    return count;
}

const char *utf8_next(const char *s)
{
    uint32_t cp;
    int len;

    if (s == NULL || *s == '\0') {
        return s;
    }
    len = utf8_decode(s, &cp);
    if (len < 1) {
        len = 1;
    }
    return s + len;
}

const char *utf8_prev(const char *start, const char *cur)
{
    const char *p;

    if (start == NULL || cur == NULL || cur <= start) {
        return start;
    }
    p = cur - 1;
    while (p > start && ((unsigned char)*p & 0xC0) == 0x80) {
        p--;
    }
    return p;
}

bool utf8_valid(const char *s)
{
    const char *p = s;
    uint32_t cp;

    if (s == NULL) {
        return true;
    }
    while (*p != '\0') {
        int len = utf8_decode(p, &cp);
        if (len < 1) {
            return false;
        }
        p += len;
    }
    return true;
}

void utf8_copy(char *dst, size_t dst_size, const char *src, size_t max_chars)
{
    size_t used = 0;
    size_t chars = 0;
    const char *p = src;
    uint32_t cp;
    int len;

    if (dst == NULL || dst_size == 0) {
        return;
    }
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    while (*p != '\0' && chars < max_chars) {
        len = utf8_decode(p, &cp);
        if (len < 1) {
            len = 1;
        }
        if (used + (size_t)len >= dst_size) {
            break;
        }
        memcpy(dst + used, p, (size_t)len);
        used += (size_t)len;
        p += len;
        chars++;
    }
    dst[used] = '\0';
}

uint32_t utf8_fold(uint32_t cp)
{
    if (cp >= 'A' && cp <= 'Z') {
        return cp + ('a' - 'A');
    }
    if (cp < 0x80) {
        return cp;
    }
    if ((cp >= 0x00C0 && cp <= 0x00C5) || (cp >= 0x00E0 && cp <= 0x00E5)) {
        return 'a';
    }
    if (cp == 0x00C7 || cp == 0x00E7) {
        return 'c';
    }
    if ((cp >= 0x00C8 && cp <= 0x00CB) || (cp >= 0x00E8 && cp <= 0x00EB)) {
        return 'e';
    }
    if ((cp >= 0x00CC && cp <= 0x00CF) || (cp >= 0x00EC && cp <= 0x00EF)) {
        return 'i';
    }
    if (cp == 0x00D1 || cp == 0x00F1) {
        return 'n';
    }
    if ((cp >= 0x00D2 && cp <= 0x00D6) || (cp >= 0x00F2 && cp <= 0x00F6)) {
        return 'o';
    }
    if ((cp >= 0x00D9 && cp <= 0x00DC) || (cp >= 0x00F9 && cp <= 0x00FC)) {
        return 'u';
    }
    if ((cp >= 0x00DD && cp <= 0x00DE) || cp == 0x00FF) {
        return 'y';
    }
    if (cp == 0x00C6 || cp == 0x00E6) {
        return 'a';
    }
    if (cp == 0x0152 || cp == 0x0153) {
        return 'o';
    }
    if (cp == 0x0160 || cp == 0x0161) {
        return 's';
    }
    if (cp == 0x0178 || cp == 0x0179 || cp == 0x017A ||
        cp == 0x017B || cp == 0x017C) {
        return 'z';
    }
    return cp;
}

static uint32_t *folded_codepoints(const char *s, size_t *out_count)
{
    size_t cap = strlen(s) + 1;
    uint32_t *values = xmalloc(cap * sizeof(uint32_t));
    size_t count = 0;
    const char *p = s;
    uint32_t cp;

    while (*p != '\0') {
        int len = utf8_decode(p, &cp);
        if (len < 1) {
            cp = (unsigned char)*p;
            len = 1;
        }
        values[count++] = utf8_fold(cp);
        p += len;
    }
    *out_count = count;
    return values;
}

bool str_contains_fold(const char *haystack, const char *needle)
{
    uint32_t *h;
    uint32_t *n;
    size_t hc;
    size_t nc;
    size_t i;
    size_t j;
    bool found = false;

    if (haystack == NULL || needle == NULL) {
        return false;
    }
    if (*needle == '\0') {
        return true;
    }
    h = folded_codepoints(haystack, &hc);
    n = folded_codepoints(needle, &nc);
    if (nc <= hc) {
        for (i = 0; i + nc <= hc && !found; i++) {
            for (j = 0; j < nc; j++) {
                if (h[i + j] != n[j]) {
                    break;
                }
            }
            if (j == nc) {
                found = true;
            }
        }
    }
    xfree(h);
    xfree(n);
    return found;
}

bool str_ieq_fold(const char *a, const char *b)
{
    uint32_t *fa;
    uint32_t *fb;
    size_t ca;
    size_t cb;
    size_t i;
    bool equal;

    if (a == NULL || b == NULL) {
        return a == b;
    }
    fa = folded_codepoints(a, &ca);
    fb = folded_codepoints(b, &cb);
    equal = ca == cb;
    for (i = 0; equal && i < ca; i++) {
        if (fa[i] != fb[i]) {
            equal = false;
        }
    }
    xfree(fa);
    xfree(fb);
    return equal;
}

bool sb_init(StrBuf *sb)
{
    if (sb == NULL) {
        return false;
    }
    sb->cap = 64;
    sb->len = 0;
    sb->data = xmalloc(sb->cap);
    sb->data[0] = '\0';
    return true;
}

void sb_free(StrBuf *sb)
{
    if (sb != NULL) {
        xfree(sb->data);
        sb->data = NULL;
        sb->len = 0;
        sb->cap = 0;
    }
}

bool sb_reserve(StrBuf *sb, size_t extra)
{
    size_t needed;
    size_t new_cap;

    if (sb == NULL || sb->data == NULL) {
        return false;
    }
    if (extra > SIZE_MAX - sb->len - 1) {
        return false;
    }
    needed = sb->len + extra + 1;
    if (needed <= sb->cap) {
        return true;
    }
    new_cap = sb->cap;
    while (new_cap < needed) {
        if (new_cap > SIZE_MAX / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }
    sb->data = xrealloc(sb->data, new_cap);
    sb->cap = new_cap;
    return true;
}

bool sb_append_n(StrBuf *sb, const char *s, size_t n)
{
    if (sb == NULL || s == NULL) {
        return false;
    }
    if (!sb_reserve(sb, n)) {
        return false;
    }
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
    return true;
}

bool sb_append(StrBuf *sb, const char *s)
{
    return s != NULL && sb_append_n(sb, s, strlen(s));
}

bool sb_append_char(StrBuf *sb, char c)
{
    return sb_append_n(sb, &c, 1);
}

bool sb_appendf(StrBuf *sb, const char *fmt, ...)
{
    va_list args;
    va_list copy;
    int needed;
    bool ok;

    if (sb == NULL || fmt == NULL) {
        return false;
    }
    va_start(args, fmt);
    va_copy(copy, args);
    needed = vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);
    if (needed < 0) {
        va_end(args);
        return false;
    }
    if (!sb_reserve(sb, (size_t)needed)) {
        va_end(args);
        return false;
    }
    vsnprintf(sb->data + sb->len, sb->cap - sb->len, fmt, args);
    va_end(args);
    sb->len += (size_t)needed;
    ok = true;
    return ok;
}

bool file_exists(const char *path)
{
    struct stat st;

    if (path == NULL) {
        return false;
    }
    return stat(path, &st) == 0;
}

void format_error(char *err, size_t err_size, const char *fmt, ...)
{
    va_list args;

    if (err == NULL || err_size == 0) {
        return;
    }
    va_start(args, fmt);
    vsnprintf(err, err_size, fmt, args);
    va_end(args);
    err[err_size - 1] = '\0';
}

bool read_file(const char *path, char **out_data, size_t *out_len,
               char *err, size_t err_size)
{
    FILE *file;
    long size;
    char *data;
    size_t read_count;

    if (path == NULL || out_data == NULL || out_len == NULL) {
        format_error(err, err_size, "Argumentos invalidos para leer el archivo.");
        return false;
    }
    *out_data = NULL;
    *out_len = 0;
    file = fopen(path, "rb");
    if (file == NULL) {
        format_error(err, err_size, "No se pudo abrir '%s': %s", path, strerror(errno));
        return false;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        format_error(err, err_size, "No se pudo posicionar en '%s'.", path);
        fclose(file);
        return false;
    }
    size = ftell(file);
    if (size < 0) {
        format_error(err, err_size, "No se pudo obtener el tamano de '%s'.", path);
        fclose(file);
        return false;
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        format_error(err, err_size, "No se pudo volver al inicio de '%s'.", path);
        fclose(file);
        return false;
    }
    data = xmalloc((size_t)size + 1);
    read_count = fread(data, 1, (size_t)size, file);
    if (read_count != (size_t)size) {
        format_error(err, err_size, "No se pudo leer completo '%s'.", path);
        xfree(data);
        fclose(file);
        return false;
    }
    data[read_count] = '\0';
    fclose(file);
    *out_data = data;
    *out_len = read_count;
    return true;
}

bool write_file(const char *path, const char *data, size_t len,
                char *err, size_t err_size)
{
    FILE *file;

    if (path == NULL || data == NULL) {
        format_error(err, err_size, "Argumentos invalidos para escribir el archivo.");
        return false;
    }
    file = fopen(path, "wb");
    if (file == NULL) {
        format_error(err, err_size, "No se pudo crear '%s': %s", path, strerror(errno));
        return false;
    }
    if (fwrite(data, 1, len, file) != len) {
        format_error(err, err_size, "No se pudo escribir completo '%s'.", path);
        fclose(file);
        return false;
    }
    if (fflush(file) != 0) {
        format_error(err, err_size, "No se pudo vaciar el buffer de '%s'.", path);
        fclose(file);
        return false;
    }
    if (fclose(file) != 0) {
        format_error(err, err_size, "No se pudo cerrar '%s'.", path);
        return false;
    }
    return true;
}

bool copy_file(const char *src, const char *dst, char *err, size_t err_size)
{
    FILE *in;
    FILE *out;
    char buffer[65536];
    size_t count;
    bool ok = true;

    if (src == NULL || dst == NULL) {
        format_error(err, err_size, "Rutas invalidas para copiar.");
        return false;
    }
    in = fopen(src, "rb");
    if (in == NULL) {
        format_error(err, err_size, "No se pudo abrir '%s': %s", src, strerror(errno));
        return false;
    }
    out = fopen(dst, "wb");
    if (out == NULL) {
        format_error(err, err_size, "No se pudo crear '%s': %s", dst, strerror(errno));
        fclose(in);
        return false;
    }
    while ((count = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        if (fwrite(buffer, 1, count, out) != count) {
            format_error(err, err_size, "No se pudo copiar '%s' a '%s'.", src, dst);
            ok = false;
            break;
        }
    }
    if (ferror(in)) {
        format_error(err, err_size, "Error al leer '%s'.", src);
        ok = false;
    }
    if (fclose(out) != 0 && ok) {
        format_error(err, err_size, "No se pudo cerrar '%s'.", dst);
        ok = false;
    }
    fclose(in);
    if (!ok) {
        remove(dst);
    }
    return ok;
}

bool remove_file(const char *path)
{
    if (path == NULL) {
        return false;
    }
    if (remove(path) == 0) {
        return true;
    }
    return errno == ENOENT;
}

bool rename_replace(const char *from, const char *to,
                    char *err, size_t err_size)
{
    if (from == NULL || to == NULL) {
        format_error(err, err_size, "Rutas invalidas para reemplazar.");
        return false;
    }
#ifdef _WIN32
    if (MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return true;
    }
    {
        DWORD code = GetLastError();
        char message[256] = "";
        FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                       NULL, code, 0, message, (DWORD)sizeof(message), NULL);
        format_error(err, err_size, "No se pudo reemplazar '%s': %s", to, message);
    }
    return false;
#else
    if (rename(from, to) == 0) {
        return true;
    }
    format_error(err, err_size, "No se pudo reemplazar '%s': %s", to, strerror(errno));
    return false;
#endif
}
