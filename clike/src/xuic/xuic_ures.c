#include "xuic/xuic_ures.h"

#include "unicodoid/unicodoid_alloc.h"

#include <string.h>

typedef struct xuic_ures_entry {
    char* key;
    xuic_ures_type_t type;
    char* string;
    int64_t integer;
} xuic_ures_entry_t;

struct xuic_ures {
    xuic_ures_entry_t* entries;
    size_t count;
    size_t capacity;
};

static xuic_status_t reserve(xuic_ures_t* bundle, size_t needed) {
    if (needed <= bundle->capacity) return XUIC_OK;
    size_t capacity = bundle->capacity ? bundle->capacity * 2 : 8;
    xuic_ures_entry_t* grown;
    while (capacity < needed) capacity *= 2;
    grown = (xuic_ures_entry_t*)unicodoid_realloc(
        bundle->entries, capacity * sizeof *grown);
    if (!grown) return XUIC_ERR_ALLOCATION;
    bundle->entries = grown;
    bundle->capacity = capacity;
    return XUIC_OK;
}

static xuic_ures_entry_t* find(const xuic_ures_t* bundle, const char* key) {
    if (!bundle || !key) return NULL;
    for (size_t i = 0; i < bundle->count; ++i) {
        if (strcmp(bundle->entries[i].key, key) == 0) return &bundle->entries[i];
    }
    return NULL;
}

static char* duplicate(const char* text) {
    size_t len = strlen(text);
    char* copy = (char*)unicodoid_malloc(len + 1);
    if (!copy) return NULL;
    memcpy(copy, text, len + 1);
    return copy;
}

xuic_ures_t* xuic_ures_open(xuic_status_t* status) {
    xuic_ures_t* bundle = (xuic_ures_t*)unicodoid_malloc(sizeof *bundle);
    if (!bundle) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    bundle->entries = NULL;
    bundle->count = 0;
    bundle->capacity = 0;
    if (status) *status = XUIC_OK;
    return bundle;
}

void xuic_ures_close(xuic_ures_t* bundle) {
    if (!bundle) return;
    for (size_t i = 0; i < bundle->count; ++i) {
        unicodoid_free(bundle->entries[i].key);
        unicodoid_free(bundle->entries[i].string);
    }
    unicodoid_free(bundle->entries);
    unicodoid_free(bundle);
}

static xuic_ures_entry_t* obtain(xuic_ures_t* bundle, const char* key, xuic_status_t* status) {
    xuic_ures_entry_t* entry = find(bundle, key);
    if (entry) {
        unicodoid_free(entry->string);
        entry->string = NULL;
        entry->integer = 0;
        return entry;
    }
    if (reserve(bundle, bundle->count + 1) != XUIC_OK) {
        if (status) *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    entry = &bundle->entries[bundle->count];
    entry->key = duplicate(key);
    if (!entry->key) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    entry->string = NULL;
    entry->integer = 0;
    entry->type = XUIC_URES_NONE;
    ++bundle->count;
    return entry;
}

xuic_status_t xuic_ures_put_string(xuic_ures_t* bundle, const char* key, const char* value) {
    xuic_status_t status = XUIC_OK;
    xuic_ures_entry_t* entry;
    if (!bundle || !key || !value) return XUIC_ERR_INVALID_ARG;
    entry = obtain(bundle, key, &status);
    if (!entry) return status;
    entry->string = duplicate(value);
    if (!entry->string) { entry->type = XUIC_URES_NONE; return XUIC_ERR_ALLOCATION; }
    entry->type = XUIC_URES_STRING;
    return XUIC_OK;
}

xuic_status_t xuic_ures_put_int(xuic_ures_t* bundle, const char* key, int64_t value) {
    xuic_status_t status = XUIC_OK;
    xuic_ures_entry_t* entry;
    if (!bundle || !key) return XUIC_ERR_INVALID_ARG;
    entry = obtain(bundle, key, &status);
    if (!entry) return status;
    entry->integer = value;
    entry->type = XUIC_URES_INT;
    return XUIC_OK;
}

xuic_ures_type_t xuic_ures_type(const xuic_ures_t* bundle, const char* key) {
    xuic_ures_entry_t* entry = find(bundle, key);
    return entry ? entry->type : XUIC_URES_NONE;
}

const char* xuic_ures_get_string(const xuic_ures_t* bundle, const char* key, const char* fallback) {
    xuic_ures_entry_t* entry = find(bundle, key);
    if (!entry || entry->type != XUIC_URES_STRING) return fallback;
    return entry->string;
}

bool xuic_ures_get_int(const xuic_ures_t* bundle, const char* key, int64_t* out) {
    xuic_ures_entry_t* entry = find(bundle, key);
    if (!entry || entry->type != XUIC_URES_INT || !out) return false;
    *out = entry->integer;
    return true;
}

size_t xuic_ures_count(const xuic_ures_t* bundle) {
    return bundle ? bundle->count : 0;
}
