#include "xuic/xuic_utrans.h"

#include "unicodoid/unicodoid_alloc.h"

#include <string.h>

typedef struct xuic_trans_rule {
    uint32_t from;
    uint32_t* to;
    size_t to_len;
} xuic_trans_rule_t;

struct xuic_utrans {
    char* id;
    xuic_trans_rule_t* rules;
    size_t count;
    size_t capacity;
};

xuic_utrans_t* xuic_utrans_open(const char* id, xuic_status_t* status) {
    xuic_utrans_t* transliterator;
    size_t len;
    if (!id) { if (status) *status = XUIC_ERR_INVALID_ARG; return NULL; }
    len = strlen(id);
    transliterator = (xuic_utrans_t*)unicodoid_malloc(sizeof *transliterator);
    if (!transliterator) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    transliterator->id = (char*)unicodoid_malloc(len + 1);
    if (!transliterator->id) {
        unicodoid_free(transliterator);
        if (status) *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    memcpy(transliterator->id, id, len + 1);
    transliterator->rules = NULL;
    transliterator->count = 0;
    transliterator->capacity = 0;
    if (status) *status = XUIC_OK;
    return transliterator;
}

void xuic_utrans_close(xuic_utrans_t* transliterator) {
    if (!transliterator) return;
    for (size_t i = 0; i < transliterator->count; ++i) {
        unicodoid_free(transliterator->rules[i].to);
    }
    unicodoid_free(transliterator->rules);
    unicodoid_free(transliterator->id);
    unicodoid_free(transliterator);
}

const char* xuic_utrans_id(const xuic_utrans_t* transliterator) {
    return transliterator ? transliterator->id : "";
}

size_t xuic_utrans_rule_count(const xuic_utrans_t* transliterator) {
    return transliterator ? transliterator->count : 0;
}

xuic_status_t xuic_utrans_add_rule(
    xuic_utrans_t* transliterator,
    uint32_t from,
    const uint32_t* to,
    size_t to_len
) {
    xuic_trans_rule_t* rule;
    if (!transliterator || (!to && to_len > 0)) return XUIC_ERR_INVALID_ARG;
    for (size_t i = 0; i < transliterator->count; ++i) {
        if (transliterator->rules[i].from == from) {
            rule = &transliterator->rules[i];
            goto have_rule;
        }
    }
    if (transliterator->count == transliterator->capacity) {
        size_t capacity = transliterator->capacity ? transliterator->capacity * 2 : 8;
        xuic_trans_rule_t* grown = (xuic_trans_rule_t*)unicodoid_realloc(
            transliterator->rules, capacity * sizeof *grown);
        if (!grown) return XUIC_ERR_ALLOCATION;
        transliterator->rules = grown;
        transliterator->capacity = capacity;
    }
    rule = &transliterator->rules[transliterator->count++];
    rule->from = from;
    rule->to = NULL;
    rule->to_len = 0;
have_rule:
    unicodoid_free(rule->to);
    rule->to = NULL;
    rule->to_len = 0;
    if (to_len > 0) {
        rule->to = (uint32_t*)unicodoid_malloc(to_len * sizeof(uint32_t));
        if (!rule->to) return XUIC_ERR_ALLOCATION;
        memcpy(rule->to, to, to_len * sizeof(uint32_t));
        rule->to_len = to_len;
    }
    return XUIC_OK;
}

xuic_status_t xuic_utrans_transliterate(
    xuic_utrans_t* transliterator,
    const uint32_t* in,
    size_t in_len,
    uint32_t* out,
    size_t cap,
    size_t* out_len
) {
    size_t pos = 0;
    if (!transliterator || (!in && in_len > 0) || !out_len) return XUIC_ERR_INVALID_ARG;
    for (size_t i = 0; i < in_len; ++i) {
        const xuic_trans_rule_t* rule = NULL;
        for (size_t r = 0; r < transliterator->count; ++r) {
            if (transliterator->rules[r].from == in[i]) {
                rule = &transliterator->rules[r];
                break;
            }
        }
        if (rule) {
            for (size_t k = 0; k < rule->to_len; ++k) {
                if (out && pos < cap) out[pos] = rule->to[k];
                ++pos;
            }
        } else {
            if (out && pos < cap) out[pos] = in[i];
            ++pos;
        }
    }
    *out_len = pos;
    return (out && pos > cap) ? XUIC_ERR_BUFFER_TOO_SMALL : XUIC_OK;
}
