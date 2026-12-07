#ifndef BIBLIOTECA_JSON_H
#define BIBLIOTECA_JSON_H

#include "model.h"
#include "util.h"

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;

struct JsonValue {
    JsonType type;
    union {
        bool boolean;
        double number;
        char *string;
        struct {
            JsonValue **items;
            size_t count;
            size_t capacity;
        } array;
        struct {
            char **keys;
            JsonValue **values;
            size_t count;
            size_t capacity;
        } object;
    } as;
};

typedef struct {
    char message[256];
    size_t line;
    size_t column;
} JsonError;

JsonValue *json_parse(const char *text, size_t length, JsonError *error);
void json_free(JsonValue *value);
const JsonValue *json_object_get(const JsonValue *object, const char *key);
bool json_get_int(const JsonValue *value, int *out);
bool json_get_bool(const JsonValue *value, bool *out);
const char *json_get_string(const JsonValue *value);

bool json_serialize_library(const Library *library, StrBuf *out,
                            char *err, size_t err_size);
bool json_parse_library(const char *text, size_t length, Library *out,
                        char *err, size_t err_size);
bool json_load_library(const char *path, Library *out,
                       char *err, size_t err_size);
bool json_save_library(const Library *library, const char *path,
                       char *err, size_t err_size);

#endif
