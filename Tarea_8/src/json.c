#include "json.h"

#include "db.h"
#include "dates.h"
#include "util.h"

#include <errno.h>
#include <float.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JSON_MAX_DEPTH 32
#define JSON_MAX_FILE_SIZE (64u * 1024u * 1024u)

typedef struct {
    const char *start;
    const char *current;
    const char *end;
    size_t line;
    size_t column;
    JsonError *error;
    bool failed;
} JsonParser;

static void json_error(JsonParser *parser, const char *fmt, ...)
{
    va_list args;

    if (parser == NULL || parser->failed) {
        return;
    }
    parser->failed = true;
    if (parser->error == NULL) {
        return;
    }
    parser->error->line = parser->line;
    parser->error->column = parser->column;
    va_start(args, fmt);
    vsnprintf(parser->error->message, sizeof(parser->error->message), fmt, args);
    va_end(args);
    parser->error->message[sizeof(parser->error->message) - 1] = '\0';
}

static char parser_peek(const JsonParser *parser)
{
    if (parser == NULL || parser->current >= parser->end) {
        return '\0';
    }
    return *parser->current;
}

static char parser_advance(JsonParser *parser)
{
    char c;

    if (parser == NULL || parser->current >= parser->end) {
        return '\0';
    }
    c = *parser->current++;
    if (c == '\n') {
        parser->line++;
        parser->column = 1;
    } else {
        parser->column++;
    }
    return c;
}

static void parser_skip_ws(JsonParser *parser)
{
    while (parser != NULL && parser->current < parser->end) {
        char c = *parser->current;
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
            break;
        }
        parser_advance(parser);
    }
}

static bool parser_expect(JsonParser *parser, char expected)
{
    if (parser_peek(parser) != expected) {
        if (parser->current >= parser->end) {
            json_error(parser, "Se esperaba '%c' pero el archivo termino.", expected);
        } else {
            json_error(parser, "Se esperaba '%c' y se encontro '%c'.",
                       expected, parser_peek(parser));
        }
        return false;
    }
    parser_advance(parser);
    return true;
}

static int hex_value(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

static bool parser_read_hex4(JsonParser *parser, uint32_t *out)
{
    uint32_t value = 0;
    int i;

    for (i = 0; i < 4; i++) {
        int digit = hex_value(parser_peek(parser));
        if (digit < 0) {
            json_error(parser, "Secuencia \\u incompleta o invalida.");
            return false;
        }
        value = (value << 4) | (uint32_t)digit;
        parser_advance(parser);
    }
    *out = value;
    return true;
}

static bool parser_parse_string(JsonParser *parser, char **out)
{
    StrBuf sb;

    if (!sb_init(&sb)) {
        json_error(parser, "No hay memoria para la cadena JSON.");
        return false;
    }
    if (!parser_expect(parser, '"')) {
        sb_free(&sb);
        return false;
    }
    while (parser->current < parser->end) {
        unsigned char c = (unsigned char)parser_peek(parser);
        if (c == '"') {
            parser_advance(parser);
            *out = sb.data;
            sb.data = NULL;
            sb_free(&sb);
            return true;
        }
        if (c == '\\') {
            parser_advance(parser);
            c = (unsigned char)parser_peek(parser);
            switch (c) {
                case '"':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '"')) goto no_memory;
                    break;
                case '\\':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '\\')) goto no_memory;
                    break;
                case '/':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '/')) goto no_memory;
                    break;
                case 'b':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '\b')) goto no_memory;
                    break;
                case 'f':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '\f')) goto no_memory;
                    break;
                case 'n':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '\n')) goto no_memory;
                    break;
                case 'r':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '\r')) goto no_memory;
                    break;
                case 't':
                    parser_advance(parser);
                    if (!sb_append_char(&sb, '\t')) goto no_memory;
                    break;
                case 'u': {
                    uint32_t code;
                    char encoded[4];
                    int encoded_len;

                    parser_advance(parser);
                    if (!parser_read_hex4(parser, &code)) {
                        sb_free(&sb);
                        return false;
                    }
                    if (code >= 0xD800 && code <= 0xDBFF) {
                        uint32_t low;
                        if (parser_peek(parser) != '\\' ||
                            (parser->current + 1 < parser->end &&
                             parser->current[1] != 'u')) {
                            json_error(parser, "Falta el segundo surrogate Unicode.");
                            sb_free(&sb);
                            return false;
                        }
                        parser_advance(parser);
                        parser_advance(parser);
                        if (!parser_read_hex4(parser, &low)) {
                            sb_free(&sb);
                            return false;
                        }
                        if (low < 0xDC00 || low > 0xDFFF) {
                            json_error(parser, "Surrogate Unicode invalido.");
                            sb_free(&sb);
                            return false;
                        }
                        code = 0x10000u + ((code - 0xD800u) << 10) +
                               (low - 0xDC00u);
                    } else if (code >= 0xDC00 && code <= 0xDFFF) {
                        json_error(parser, "Surrogate Unicode sin pareja.");
                        sb_free(&sb);
                        return false;
                    }
                    encoded_len = utf8_encode(code, encoded);
                    if (encoded_len <= 0 ||
                        !sb_append_n(&sb, encoded, (size_t)encoded_len)) {
                        json_error(parser, "Caracter Unicode invalido.");
                        sb_free(&sb);
                        return false;
                    }
                    break;
                }
                default:
                    json_error(parser, "Escape JSON desconocido: \\%c.", c);
                    sb_free(&sb);
                    return false;
            }
        } else if (c < 0x20) {
            json_error(parser, "Caracter de control sin escapar en una cadena.");
            sb_free(&sb);
            return false;
        } else {
            parser_advance(parser);
            if (!sb_append_char(&sb, (char)c)) goto no_memory;
        }
    }
    json_error(parser, "Cadena JSON sin comilla de cierre.");
    sb_free(&sb);
    return false;

no_memory:
    json_error(parser, "No hay memoria para la cadena JSON.");
    sb_free(&sb);
    return false;
}

static bool parser_parse_number(JsonParser *parser, double *out)
{
    const char *start = parser->current;
    const char *p = parser->current;
    char *copy;
    char *endptr;
    double value;

    if (p < parser->end && *p == '-') {
        p++;
    }
    if (p >= parser->end) {
        json_error(parser, "Numero JSON incompleto.");
        return false;
    }
    if (*p == '0') {
        p++;
    } else if (*p >= '1' && *p <= '9') {
        while (p < parser->end && *p >= '0' && *p <= '9') {
            p++;
        }
    } else {
        json_error(parser, "Numero JSON invalido.");
        return false;
    }
    if (p < parser->end && *p == '.') {
        p++;
        if (p >= parser->end || *p < '0' || *p > '9') {
            json_error(parser, "Parte decimal incompleta en un numero JSON.");
            return false;
        }
        while (p < parser->end && *p >= '0' && *p <= '9') {
            p++;
        }
    }
    if (p < parser->end && (*p == 'e' || *p == 'E')) {
        p++;
        if (p < parser->end && (*p == '+' || *p == '-')) {
            p++;
        }
        if (p >= parser->end || *p < '0' || *p > '9') {
            json_error(parser, "Exponente incompleto en un numero JSON.");
            return false;
        }
        while (p < parser->end && *p >= '0' && *p <= '9') {
            p++;
        }
    }
    copy = xstrndup(start, (size_t)(p - start));
    errno = 0;
    value = strtod(copy, &endptr);
    if (errno == ERANGE || endptr == copy || *endptr != '\0' ||
        value != value || value > DBL_MAX || value < -DBL_MAX) {
        xfree(copy);
        json_error(parser, "Numero JSON fuera de rango.");
        return false;
    }
    xfree(copy);
    while (parser->current < p) {
        parser_advance(parser);
    }
    *out = value;
    return true;
}

static JsonValue *json_value_new(JsonType type)
{
    JsonValue *value = xcalloc(1, sizeof(JsonValue));
    value->type = type;
    return value;
}

static bool json_array_push(JsonValue *array, JsonValue *item)
{
    if (array->as.array.count == array->as.array.capacity) {
        size_t capacity = array->as.array.capacity == 0
                              ? 4
                              : array->as.array.capacity * 2;
        if (capacity < array->as.array.capacity) {
            return false;
        }
        array->as.array.items = xrealloc(array->as.array.items,
                                         capacity * sizeof(JsonValue *));
        array->as.array.capacity = capacity;
    }
    array->as.array.items[array->as.array.count++] = item;
    return true;
}

static bool json_object_has(const JsonValue *object, const char *key)
{
    size_t i;

    if (object == NULL || object->type != JSON_OBJECT || key == NULL) {
        return false;
    }
    for (i = 0; i < object->as.object.count; i++) {
        if (strcmp(object->as.object.keys[i], key) == 0) {
            return true;
        }
    }
    return false;
}

static bool json_object_put(JsonValue *object, char *key, JsonValue *value)
{
    if (object->as.object.count == object->as.object.capacity) {
        size_t capacity = object->as.object.capacity == 0
                              ? 4
                              : object->as.object.capacity * 2;
        if (capacity < object->as.object.capacity) {
            return false;
        }
        object->as.object.keys = xrealloc(object->as.object.keys,
                                          capacity * sizeof(char *));
        object->as.object.values = xrealloc(object->as.object.values,
                                            capacity * sizeof(JsonValue *));
        object->as.object.capacity = capacity;
    }
    object->as.object.keys[object->as.object.count] = key;
    object->as.object.values[object->as.object.count] = value;
    object->as.object.count++;
    return true;
}

static JsonValue *parser_parse_value(JsonParser *parser, int depth);

static JsonValue *parser_parse_array(JsonParser *parser, int depth)
{
    JsonValue *array = json_value_new(JSON_ARRAY);

    if (!parser_expect(parser, '[')) {
        json_free(array);
        return NULL;
    }
    parser_skip_ws(parser);
    if (parser_peek(parser) == ']') {
        parser_advance(parser);
        return array;
    }
    for (;;) {
        JsonValue *item;

        parser_skip_ws(parser);
        item = parser_parse_value(parser, depth + 1);
        if (item == NULL) {
            json_free(array);
            return NULL;
        }
        if (!json_array_push(array, item)) {
            json_free(item);
            json_free(array);
            json_error(parser, "No hay memoria para el arreglo JSON.");
            return NULL;
        }
        parser_skip_ws(parser);
        if (parser_peek(parser) == ',') {
            parser_advance(parser);
            parser_skip_ws(parser);
            if (parser_peek(parser) == ']') {
                json_error(parser, "Coma final no permitida en un arreglo JSON.");
                json_free(array);
                return NULL;
            }
            continue;
        }
        if (parser_peek(parser) == ']') {
            parser_advance(parser);
            return array;
        }
        json_error(parser, "Se esperaba ',' o ']' en un arreglo JSON.");
        json_free(array);
        return NULL;
    }
}

static JsonValue *parser_parse_object(JsonParser *parser, int depth)
{
    JsonValue *object = json_value_new(JSON_OBJECT);

    if (!parser_expect(parser, '{')) {
        json_free(object);
        return NULL;
    }
    parser_skip_ws(parser);
    if (parser_peek(parser) == '}') {
        parser_advance(parser);
        return object;
    }
    for (;;) {
        char *key = NULL;
        JsonValue *value;

        parser_skip_ws(parser);
        if (parser_peek(parser) != '"') {
            json_error(parser, "Se esperaba una clave de texto en el objeto JSON.");
            json_free(object);
            return NULL;
        }
        if (!parser_parse_string(parser, &key)) {
            json_free(object);
            return NULL;
        }
        if (json_object_has(object, key)) {
            json_error(parser, "Clave duplicada en el objeto JSON: '%s'.", key);
            xfree(key);
            json_free(object);
            return NULL;
        }
        parser_skip_ws(parser);
        if (!parser_expect(parser, ':')) {
            xfree(key);
            json_free(object);
            return NULL;
        }
        parser_skip_ws(parser);
        value = parser_parse_value(parser, depth + 1);
        if (value == NULL) {
            xfree(key);
            json_free(object);
            return NULL;
        }
        if (!json_object_put(object, key, value)) {
            xfree(key);
            json_free(value);
            json_free(object);
            json_error(parser, "No hay memoria para el objeto JSON.");
            return NULL;
        }
        parser_skip_ws(parser);
        if (parser_peek(parser) == ',') {
            parser_advance(parser);
            parser_skip_ws(parser);
            if (parser_peek(parser) == '}') {
                json_error(parser, "Coma final no permitida en un objeto JSON.");
                json_free(object);
                return NULL;
            }
            continue;
        }
        if (parser_peek(parser) == '}') {
            parser_advance(parser);
            return object;
        }
        json_error(parser, "Se esperaba ',' o '}' en un objeto JSON.");
        json_free(object);
        return NULL;
    }
}

static JsonValue *parser_parse_value(JsonParser *parser, int depth)
{
    char c;

    if (depth > JSON_MAX_DEPTH) {
        json_error(parser, "El JSON supera la profundidad maxima de %d niveles.",
                   JSON_MAX_DEPTH);
        return NULL;
    }
    parser_skip_ws(parser);
    c = parser_peek(parser);
    if (c == '{') {
        return parser_parse_object(parser, depth);
    }
    if (c == '[') {
        return parser_parse_array(parser, depth);
    }
    if (c == '"') {
        JsonValue *value = json_value_new(JSON_STRING);
        if (!parser_parse_string(parser, &value->as.string)) {
            json_free(value);
            return NULL;
        }
        return value;
    }
    if (c == '-' || (c >= '0' && c <= '9')) {
        JsonValue *value = json_value_new(JSON_NUMBER);
        if (!parser_parse_number(parser, &value->as.number)) {
            json_free(value);
            return NULL;
        }
        return value;
    }
    if (c == 't') {
        static const char *literal = "true";
        size_t i;
        for (i = 0; i < 4; i++) {
            if (parser_peek(parser) != literal[i]) {
                json_error(parser, "Literal JSON invalido; se esperaba 'true'.");
                return NULL;
            }
            parser_advance(parser);
        }
        {
            JsonValue *value = json_value_new(JSON_BOOL);
            value->as.boolean = true;
            return value;
        }
    }
    if (c == 'f') {
        static const char *literal = "false";
        size_t i;
        for (i = 0; i < 5; i++) {
            if (parser_peek(parser) != literal[i]) {
                json_error(parser, "Literal JSON invalido; se esperaba 'false'.");
                return NULL;
            }
            parser_advance(parser);
        }
        {
            JsonValue *value = json_value_new(JSON_BOOL);
            value->as.boolean = false;
            return value;
        }
    }
    if (c == 'n') {
        static const char *literal = "null";
        size_t i;
        for (i = 0; i < 4; i++) {
            if (parser_peek(parser) != literal[i]) {
                json_error(parser, "Literal JSON invalido; se esperaba 'null'.");
                return NULL;
            }
            parser_advance(parser);
        }
        return json_value_new(JSON_NULL);
    }
    if (c == '\0') {
        json_error(parser, "Se esperaba un valor JSON y el archivo termino.");
    } else {
        json_error(parser, "Se esperaba un valor JSON y se encontro '%c'.", c);
    }
    return NULL;
}

JsonValue *json_parse(const char *text, size_t length, JsonError *error)
{
    JsonParser parser;
    JsonValue *root;

    if (error != NULL) {
        error->message[0] = '\0';
        error->line = 0;
        error->column = 0;
    }
    if (text == NULL) {
        if (error != NULL) {
            snprintf(error->message, sizeof(error->message),
                     "El contenido JSON es nulo.");
        }
        return NULL;
    }
    parser.start = text;
    parser.current = text;
    parser.end = text + length;
    parser.line = 1;
    parser.column = 1;
    parser.error = error;
    parser.failed = false;

    if (length >= 3 && (unsigned char)text[0] == 0xEF &&
        (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) {
        parser.current += 3;
        parser.column = 1;
    }
    parser_skip_ws(&parser);
    root = parser_parse_value(&parser, 1);
    if (root == NULL) {
        return NULL;
    }
    parser_skip_ws(&parser);
    if (parser.current != parser.end) {
        json_error(&parser, "Contenido adicional despues del valor JSON.");
        json_free(root);
        return NULL;
    }
    return root;
}

void json_free(JsonValue *value)
{
    size_t i;

    if (value == NULL) {
        return;
    }
    switch (value->type) {
        case JSON_STRING:
            xfree(value->as.string);
            break;
        case JSON_ARRAY:
            for (i = 0; i < value->as.array.count; i++) {
                json_free(value->as.array.items[i]);
            }
            xfree(value->as.array.items);
            break;
        case JSON_OBJECT:
            for (i = 0; i < value->as.object.count; i++) {
                xfree(value->as.object.keys[i]);
                json_free(value->as.object.values[i]);
            }
            xfree(value->as.object.keys);
            xfree(value->as.object.values);
            break;
        default:
            break;
    }
    xfree(value);
}

const JsonValue *json_object_get(const JsonValue *object, const char *key)
{
    size_t i;

    if (object == NULL || object->type != JSON_OBJECT || key == NULL) {
        return NULL;
    }
    for (i = 0; i < object->as.object.count; i++) {
        if (strcmp(object->as.object.keys[i], key) == 0) {
            return object->as.object.values[i];
        }
    }
    return NULL;
}

bool json_get_int(const JsonValue *value, int *out)
{
    double number;
    long long integer;

    if (value == NULL || value->type != JSON_NUMBER || out == NULL) {
        return false;
    }
    number = value->as.number;
    if (!(number >= (double)INT_MIN && number <= (double)INT_MAX)) {
        return false;
    }
    integer = (long long)number;
    if ((double)integer != number) {
        return false;
    }
    *out = (int)integer;
    return true;
}

bool json_get_bool(const JsonValue *value, bool *out)
{
    if (value == NULL || value->type != JSON_BOOL || out == NULL) {
        return false;
    }
    *out = value->as.boolean;
    return true;
}

const char *json_get_string(const JsonValue *value)
{
    if (value == NULL || value->type != JSON_STRING) {
        return NULL;
    }
    return value->as.string;
}

static bool json_write_string(StrBuf *out, const char *text)
{
    const unsigned char *p = (const unsigned char *)(text != NULL ? text : "");

    if (!sb_append_char(out, '"')) {
        return false;
    }
    while (*p != '\0') {
        switch (*p) {
            case '"':
                if (!sb_append(out, "\\\"")) return false;
                break;
            case '\\':
                if (!sb_append(out, "\\\\")) return false;
                break;
            case '\b':
                if (!sb_append(out, "\\b")) return false;
                break;
            case '\f':
                if (!sb_append(out, "\\f")) return false;
                break;
            case '\n':
                if (!sb_append(out, "\\n")) return false;
                break;
            case '\r':
                if (!sb_append(out, "\\r")) return false;
                break;
            case '\t':
                if (!sb_append(out, "\\t")) return false;
                break;
            default:
                if (*p < 0x20) {
                    if (!sb_appendf(out, "\\u%04X", (unsigned int)*p)) {
                        return false;
                    }
                } else if (!sb_append_char(out, (char)*p)) {
                    return false;
                }
                break;
        }
        p++;
    }
    return sb_append_char(out, '"');
}

static bool json_write_indent(StrBuf *out, int level)
{
    int i;
    for (i = 0; i < level; i++) {
        if (!sb_append(out, "  ")) {
            return false;
        }
    }
    return true;
}

static bool json_write_date(StrBuf *out, Date date)
{
    char text[11];
    date_format(date, text);
    return json_write_string(out, text);
}

static bool json_write_book(StrBuf *out, const Book *book, int indent)
{
    if (!json_write_indent(out, indent) || !sb_append(out, "{\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"id\": %d,\n", book->id)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"titulo\": ") ||
        !json_write_string(out, book->title) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"autor\": ") ||
        !json_write_string(out, book->author) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"isbn\": ") ||
        !json_write_string(out, book->isbn) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"categoria\": ") ||
        !json_write_string(out, book->category) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"anio\": %d,\n", book->year)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"ejemplares\": %d,\n", book->total_copies)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"activo\": %s\n", book->active ? "true" : "false")) {
        return false;
    }
    return json_write_indent(out, indent) && sb_append(out, "}");
}

static bool json_write_student(StrBuf *out, const Student *student, int indent)
{
    if (!json_write_indent(out, indent) || !sb_append(out, "{\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"id\": %d,\n", student->id)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"matricula\": ") ||
        !json_write_string(out, student->matricula) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"nombre\": ") ||
        !json_write_string(out, student->first_name) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"apellido\": ") ||
        !json_write_string(out, student->last_name) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"carrera\": ") ||
        !json_write_string(out, student->career) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"correo\": ") ||
        !json_write_string(out, student->email) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"telefono\": ") ||
        !json_write_string(out, student->phone) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"activo\": %s\n", student->active ? "true" : "false")) {
        return false;
    }
    return json_write_indent(out, indent) && sb_append(out, "}");
}

static bool json_write_employee(StrBuf *out, const Employee *employee, int indent)
{
    if (!json_write_indent(out, indent) || !sb_append(out, "{\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"id\": %d,\n", employee->id)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"codigo\": ") ||
        !json_write_string(out, employee->code) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"nombre\": ") ||
        !json_write_string(out, employee->first_name) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"apellido\": ") ||
        !json_write_string(out, employee->last_name) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"cargo\": ") ||
        !json_write_string(out, employee->position) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"correo\": ") ||
        !json_write_string(out, employee->email) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"telefono\": ") ||
        !json_write_string(out, employee->phone) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"activo\": %s\n", employee->active ? "true" : "false")) {
        return false;
    }
    return json_write_indent(out, indent) && sb_append(out, "}");
}

static bool json_write_loan(StrBuf *out, const Loan *loan, int indent)
{
    if (!json_write_indent(out, indent) || !sb_append(out, "{\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"id\": %d,\n", loan->id)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"libro_id\": %d,\n", loan->book_id)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"estudiante_id\": %d,\n", loan->student_id)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_appendf(out, "\"empleado_id\": %d,\n", loan->employee_id)) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"fecha_prestamo\": ") ||
        !json_write_date(out, loan->loan_date) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"fecha_vencimiento\": ") ||
        !json_write_date(out, loan->due_date) ||
        !sb_append(out, ",\n")) return false;
    if (!json_write_indent(out, indent + 1) ||
        !sb_append(out, "\"fecha_devolucion\": ")) return false;
    if (loan->returned) {
        if (!json_write_date(out, loan->return_date) || !sb_append(out, "\n")) {
            return false;
        }
    } else if (!sb_append(out, "null\n")) {
        return false;
    }
    return json_write_indent(out, indent) && sb_append(out, "}");
}

static bool json_write_array(StrBuf *out, const char *key, size_t count,
                             int indent, const Library *library, int kind)
{
    size_t i;

    if (!json_write_indent(out, indent) ||
        !json_write_string(out, key) ||
        !sb_append(out, ": ")) return false;
    if (count == 0) {
        return sb_append(out, "[]");
    }
    if (!sb_append(out, "[\n")) return false;
    for (i = 0; i < count; i++) {
        bool ok;
        switch (kind) {
            case 0:
                ok = json_write_book(out, &library->books[i], indent + 1);
                break;
            case 1:
                ok = json_write_student(out, &library->students[i], indent + 1);
                break;
            case 2:
                ok = json_write_employee(out, &library->employees[i], indent + 1);
                break;
            default:
                ok = json_write_loan(out, &library->loans[i], indent + 1);
                break;
        }
        if (!ok) {
            return false;
        }
        if (i + 1 < count && !sb_append(out, ",\n")) {
            return false;
        }
        if (i + 1 < count) {
            continue;
        }
        if (!sb_append(out, "\n")) {
            return false;
        }
    }
    return json_write_indent(out, indent) && sb_append(out, "]");
}

bool json_serialize_library(const Library *library, StrBuf *out,
                            char *err, size_t err_size)
{
    if (library == NULL || out == NULL) {
        format_error(err, err_size, "No hay datos para serializar.");
        return false;
    }
    if (!sb_append(out, "{\n")) goto no_memory;
    if (!json_write_indent(out, 1) ||
        !sb_appendf(out, "\"version\": %d,\n", JSON_SCHEMA_VERSION)) {
        goto no_memory;
    }
    if (!json_write_indent(out, 1) || !sb_append(out, "\"config\": {\n")) {
        goto no_memory;
    }
    if (!json_write_indent(out, 2) ||
        !sb_appendf(out, "\"dias_prestamo\": %d\n", library->loan_days)) {
        goto no_memory;
    }
    if (!json_write_indent(out, 1) || !sb_append(out, "},\n")) goto no_memory;
    if (!json_write_array(out, "libros", library->book_count, 1, library, 0) ||
        !sb_append(out, ",\n")) goto no_memory;
    if (!json_write_array(out, "estudiantes", library->student_count, 1,
                          library, 1) ||
        !sb_append(out, ",\n")) goto no_memory;
    if (!json_write_array(out, "empleados", library->employee_count, 1,
                          library, 2) ||
        !sb_append(out, ",\n")) goto no_memory;
    if (!json_write_array(out, "prestamos", library->loan_count, 1,
                          library, 3) ||
        !sb_append(out, "\n}\n")) goto no_memory;
    return true;

no_memory:
    format_error(err, err_size, "No hay memoria para serializar el JSON.");
    return false;
}

static bool json_read_int_field(const JsonValue *object, const char *key,
                                int *out, const char *context,
                                char *err, size_t err_size)
{
    const JsonValue *value = json_object_get(object, key);

    if (value == NULL) {
        format_error(err, err_size, "Falta el campo '%s' en %s.", key, context);
        return false;
    }
    if (!json_get_int(value, out)) {
        format_error(err, err_size,
                     "El campo '%s' de %s debe ser un numero entero.", key,
                     context);
        return false;
    }
    return true;
}

static bool json_read_bool_field(const JsonValue *object, const char *key,
                                 bool *out, const char *context,
                                 char *err, size_t err_size)
{
    const JsonValue *value = json_object_get(object, key);

    if (value == NULL) {
        format_error(err, err_size, "Falta el campo '%s' en %s.", key, context);
        return false;
    }
    if (!json_get_bool(value, out)) {
        format_error(err, err_size,
                     "El campo '%s' de %s debe ser booleano.", key, context);
        return false;
    }
    return true;
}

static bool json_read_string_field(const JsonValue *object, const char *key,
                                   bool required, char **out,
                                   const char *context,
                                   char *err, size_t err_size)
{
    const JsonValue *value = json_object_get(object, key);

    *out = NULL;
    if (value == NULL || value->type == JSON_NULL) {
        if (required) {
            format_error(err, err_size, "Falta el campo '%s' en %s.", key,
                         context);
            return false;
        }
        *out = xstrdup("");
        return true;
    }
    if (value->type != JSON_STRING) {
        format_error(err, err_size, "El campo '%s' de %s debe ser texto.",
                     key, context);
        return false;
    }
    *out = xstrdup(value->as.string);
    return true;
}

static bool json_parse_book(const JsonValue *object, Library *library,
                            size_t index, char *err, size_t err_size)
{
    char context[64];
    char *title = NULL;
    char *author = NULL;
    char *isbn = NULL;
    char *category = NULL;
    int id;
    int year;
    int copies;
    bool active;
    Book *book;

    snprintf(context, sizeof(context), "libros[%lu]", (unsigned long)index);
    if (!json_read_int_field(object, "id", &id, context, err, err_size) ||
        !json_read_string_field(object, "titulo", true, &title, context,
                                err, err_size) ||
        !json_read_string_field(object, "autor", true, &author, context,
                                err, err_size) ||
        !json_read_string_field(object, "isbn", false, &isbn, context,
                                err, err_size) ||
        !json_read_string_field(object, "categoria", false, &category, context,
                                err, err_size) ||
        !json_read_int_field(object, "anio", &year, context, err, err_size) ||
        !json_read_int_field(object, "ejemplares", &copies, context,
                             err, err_size) ||
        !json_read_bool_field(object, "activo", &active, context,
                              err, err_size)) {
        goto fail;
    }
    book = library_alloc_book(library);
    book->id = id;
    book->title = title;
    book->author = author;
    book->isbn = isbn;
    book->category = category;
    book->year = year;
    book->total_copies = copies;
    book->available_copies = copies;
    book->active = active;
    return true;

fail:
    xfree(title);
    xfree(author);
    xfree(isbn);
    xfree(category);
    return false;
}

static bool json_parse_student(const JsonValue *object, Library *library,
                               size_t index, char *err, size_t err_size)
{
    char context[64];
    char *matricula = NULL;
    char *first_name = NULL;
    char *last_name = NULL;
    char *career = NULL;
    char *email = NULL;
    char *phone = NULL;
    int id;
    bool active;
    Student *student;

    snprintf(context, sizeof(context), "estudiantes[%lu]",
             (unsigned long)index);
    if (!json_read_int_field(object, "id", &id, context, err, err_size) ||
        !json_read_string_field(object, "matricula", true, &matricula, context,
                                err, err_size) ||
        !json_read_string_field(object, "nombre", true, &first_name, context,
                                err, err_size) ||
        !json_read_string_field(object, "apellido", true, &last_name, context,
                                err, err_size) ||
        !json_read_string_field(object, "carrera", true, &career, context,
                                err, err_size) ||
        !json_read_string_field(object, "correo", false, &email, context,
                                err, err_size) ||
        !json_read_string_field(object, "telefono", false, &phone, context,
                                err, err_size) ||
        !json_read_bool_field(object, "activo", &active, context,
                              err, err_size)) {
        goto fail;
    }
    student = library_alloc_student(library);
    student->id = id;
    student->matricula = matricula;
    student->first_name = first_name;
    student->last_name = last_name;
    student->career = career;
    student->email = email;
    student->phone = phone;
    student->active = active;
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

static bool json_parse_employee(const JsonValue *object, Library *library,
                                size_t index, char *err, size_t err_size)
{
    char context[64];
    char *code = NULL;
    char *first_name = NULL;
    char *last_name = NULL;
    char *position = NULL;
    char *email = NULL;
    char *phone = NULL;
    int id;
    bool active;
    Employee *employee;

    snprintf(context, sizeof(context), "empleados[%lu]",
             (unsigned long)index);
    if (!json_read_int_field(object, "id", &id, context, err, err_size) ||
        !json_read_string_field(object, "codigo", true, &code, context,
                                err, err_size) ||
        !json_read_string_field(object, "nombre", true, &first_name, context,
                                err, err_size) ||
        !json_read_string_field(object, "apellido", true, &last_name, context,
                                err, err_size) ||
        !json_read_string_field(object, "cargo", true, &position, context,
                                err, err_size) ||
        !json_read_string_field(object, "correo", false, &email, context,
                                err, err_size) ||
        !json_read_string_field(object, "telefono", false, &phone, context,
                                err, err_size) ||
        !json_read_bool_field(object, "activo", &active, context,
                              err, err_size)) {
        goto fail;
    }
    employee = library_alloc_employee(library);
    employee->id = id;
    employee->code = code;
    employee->first_name = first_name;
    employee->last_name = last_name;
    employee->position = position;
    employee->email = email;
    employee->phone = phone;
    employee->active = active;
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

static bool json_parse_loan(const JsonValue *object, Library *library,
                            size_t index, char *err, size_t err_size)
{
    char context[64];
    char *loan_text = NULL;
    char *due_text = NULL;
    int id;
    int book_id;
    int student_id;
    int employee_id;
    Date loan_date;
    Date due_date;
    Date return_date = {0, 0, 0};
    bool returned = false;
    const JsonValue *return_value;
    Loan *loan;

    snprintf(context, sizeof(context), "prestamos[%lu]", (unsigned long)index);
    if (!json_read_int_field(object, "id", &id, context, err, err_size) ||
        !json_read_int_field(object, "libro_id", &book_id, context,
                             err, err_size) ||
        !json_read_int_field(object, "estudiante_id", &student_id, context,
                             err, err_size) ||
        !json_read_int_field(object, "empleado_id", &employee_id, context,
                             err, err_size) ||
        !json_read_string_field(object, "fecha_prestamo", true, &loan_text,
                                context, err, err_size) ||
        !json_read_string_field(object, "fecha_vencimiento", true, &due_text,
                                context, err, err_size)) {
        goto fail;
    }
    if (!date_parse(loan_text, &loan_date)) {
        format_error(err, err_size,
                     "La fecha_prestamo de %s no es una fecha valida.",
                     context);
        goto fail;
    }
    if (!date_parse(due_text, &due_date)) {
        format_error(err, err_size,
                     "La fecha_vencimiento de %s no es una fecha valida.",
                     context);
        goto fail;
    }
    return_value = json_object_get(object, "fecha_devolucion");
    if (return_value == NULL) {
        format_error(err, err_size, "Falta el campo 'fecha_devolucion' en %s.",
                     context);
        goto fail;
    }
    if (return_value->type == JSON_NULL) {
        returned = false;
    } else if (return_value->type == JSON_STRING) {
        if (!date_parse(return_value->as.string, &return_date)) {
            format_error(err, err_size,
                         "La fecha_devolucion de %s no es una fecha valida.",
                         context);
            goto fail;
        }
        returned = true;
    } else {
        format_error(err, err_size,
                     "El campo 'fecha_devolucion' de %s debe ser texto o null.",
                     context);
        goto fail;
    }
    loan = library_alloc_loan(library);
    loan->id = id;
    loan->book_id = book_id;
    loan->student_id = student_id;
    loan->employee_id = employee_id;
    loan->loan_date = loan_date;
    loan->due_date = due_date;
    loan->returned = returned;
    loan->return_date = return_date;
    xfree(loan_text);
    xfree(due_text);
    return true;

fail:
    xfree(loan_text);
    xfree(due_text);
    return false;
}

static bool json_array_items(const JsonValue *root, const char *key,
                             const JsonValue **out, char *err, size_t err_size)
{
    const JsonValue *value = json_object_get(root, key);

    if (value == NULL) {
        format_error(err, err_size, "Falta el arreglo '%s' en el JSON.", key);
        return false;
    }
    if (value->type != JSON_ARRAY) {
        format_error(err, err_size, "El campo '%s' debe ser un arreglo.", key);
        return false;
    }
    *out = value;
    return true;
}

bool json_parse_library(const char *text, size_t length, Library *out,
                        char *err, size_t err_size)
{
    JsonError parse_error;
    JsonValue *root;
    const JsonValue *books;
    const JsonValue *students;
    const JsonValue *employees;
    const JsonValue *loans;
    const JsonValue *config;
    const JsonValue *version_value;
    Library temp;
    int version;
    int loan_days;
    size_t i;

    if (text == NULL || out == NULL) {
        format_error(err, err_size, "No hay datos JSON para cargar.");
        return false;
    }
    if (length > JSON_MAX_FILE_SIZE) {
        format_error(err, err_size,
                     "El archivo JSON supera el limite de 64 MB.");
        return false;
    }
    root = json_parse(text, length, &parse_error);
    if (root == NULL) {
        format_error(err, err_size, "JSON invalido en linea %lu, columna %lu: %s",
                     (unsigned long)parse_error.line,
                     (unsigned long)parse_error.column,
                     parse_error.message[0] != '\0' ? parse_error.message
                                                    : "error de sintaxis");
        return false;
    }
    if (root->type != JSON_OBJECT) {
        format_error(err, err_size, "La raiz del JSON debe ser un objeto.");
        json_free(root);
        return false;
    }
    version_value = json_object_get(root, "version");
    if (version_value == NULL || !json_get_int(version_value, &version)) {
        format_error(err, err_size,
                     "El campo 'version' debe ser un numero entero.");
        json_free(root);
        return false;
    }
    if (version > JSON_SCHEMA_VERSION) {
        format_error(err, err_size,
                     "El archivo fue creado por una version mas reciente (%d; soportada %d).",
                     version, JSON_SCHEMA_VERSION);
        json_free(root);
        return false;
    }
    if (version != JSON_SCHEMA_VERSION) {
        format_error(err, err_size,
                     "Version de esquema no soportada: %d.", version);
        json_free(root);
        return false;
    }
    config = json_object_get(root, "config");
    if (config == NULL || config->type != JSON_OBJECT) {
        format_error(err, err_size, "Falta el objeto 'config' en el JSON.");
        json_free(root);
        return false;
    }
    if (!json_read_int_field(config, "dias_prestamo", &loan_days, "config",
                             err, err_size)) {
        json_free(root);
        return false;
    }
    if (loan_days < MIN_LOAN_DAYS || loan_days > MAX_LOAN_DAYS) {
        format_error(err, err_size,
                     "El plazo 'dias_prestamo' debe estar entre %d y %d.",
                     MIN_LOAN_DAYS, MAX_LOAN_DAYS);
        json_free(root);
        return false;
    }
    if (!json_array_items(root, "libros", &books, err, err_size) ||
        !json_array_items(root, "estudiantes", &students, err, err_size) ||
        !json_array_items(root, "empleados", &employees, err, err_size) ||
        !json_array_items(root, "prestamos", &loans, err, err_size)) {
        json_free(root);
        return false;
    }

    library_init(&temp);
    temp.loan_days = loan_days;
    for (i = 0; i < books->as.array.count; i++) {
        if (books->as.array.items[i]->type != JSON_OBJECT) {
            format_error(err, err_size, "El elemento libros[%lu] debe ser un objeto.",
                         (unsigned long)i);
            goto fail;
        }
        if (!json_parse_book(books->as.array.items[i], &temp, i,
                             err, err_size)) {
            goto fail;
        }
    }
    for (i = 0; i < students->as.array.count; i++) {
        if (students->as.array.items[i]->type != JSON_OBJECT) {
            format_error(err, err_size,
                         "El elemento estudiantes[%lu] debe ser un objeto.",
                         (unsigned long)i);
            goto fail;
        }
        if (!json_parse_student(students->as.array.items[i], &temp, i,
                                err, err_size)) {
            goto fail;
        }
    }
    for (i = 0; i < employees->as.array.count; i++) {
        if (employees->as.array.items[i]->type != JSON_OBJECT) {
            format_error(err, err_size,
                         "El elemento empleados[%lu] debe ser un objeto.",
                         (unsigned long)i);
            goto fail;
        }
        if (!json_parse_employee(employees->as.array.items[i], &temp, i,
                                 err, err_size)) {
            goto fail;
        }
    }
    for (i = 0; i < loans->as.array.count; i++) {
        if (loans->as.array.items[i]->type != JSON_OBJECT) {
            format_error(err, err_size,
                         "El elemento prestamos[%lu] debe ser un objeto.",
                         (unsigned long)i);
            goto fail;
        }
        if (!json_parse_loan(loans->as.array.items[i], &temp, i,
                             err, err_size)) {
            goto fail;
        }
    }

    library_recompute_next_ids(&temp);
    db_recalculate_availability(&temp);
    if (!db_validate_integrity(&temp, err, err_size)) {
        goto fail;
    }
    json_free(root);
    library_free(out);
    *out = temp;
    return true;

fail:
    json_free(root);
    library_free(&temp);
    return false;
}

bool json_load_library(const char *path, Library *out,
                       char *err, size_t err_size)
{
    char *data = NULL;
    size_t length = 0;
    bool ok;

    if (path == NULL || out == NULL) {
        format_error(err, err_size, "Ruta o biblioteca invalida.");
        return false;
    }
    if (!file_exists(path)) {
        return true;
    }
    if (!read_file(path, &data, &length, err, err_size)) {
        return false;
    }
    ok = json_parse_library(data, length, out, err, err_size);
    xfree(data);
    return ok;
}

static char *path_with_suffix(const char *path, const char *suffix)
{
    size_t path_len = strlen(path);
    size_t suffix_len = strlen(suffix);
    char *result = xmalloc(path_len + suffix_len + 1);

    memcpy(result, path, path_len);
    memcpy(result + path_len, suffix, suffix_len + 1);
    return result;
}

bool json_save_library(const Library *library, const char *path,
                       char *err, size_t err_size)
{
    StrBuf buffer;
    char *temp_path;
    char *backup_path;
    bool existed;
    bool ok = false;

    if (library == NULL || path == NULL || path[0] == '\0') {
        format_error(err, err_size, "Ruta o biblioteca invalida.");
        return false;
    }
    if (!sb_init(&buffer)) {
        format_error(err, err_size, "No hay memoria para guardar el JSON.");
        return false;
    }
    if (!json_serialize_library(library, &buffer, err, err_size)) {
        sb_free(&buffer);
        return false;
    }
    temp_path = path_with_suffix(path, ".tmp");
    backup_path = path_with_suffix(path, ".bak");
    existed = file_exists(path);

    if (!write_file(temp_path, buffer.data, buffer.len, err, err_size)) {
        remove_file(temp_path);
        goto done;
    }
    if (existed && !copy_file(path, backup_path, err, err_size)) {
        remove_file(temp_path);
        goto done;
    }
    if (!rename_replace(temp_path, path, err, err_size)) {
        remove_file(temp_path);
        goto done;
    }
    ok = true;

done:
    xfree(temp_path);
    xfree(backup_path);
    sb_free(&buffer);
    return ok;
}
