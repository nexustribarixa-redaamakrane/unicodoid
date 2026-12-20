#include "xuic/xuic_umsg.h"

#include "unicodoid/unicodoid_alloc.h"

#include <string.h>

struct xuic_umsg {
    char* pattern;
    char* locale;
};

static char* duplicate(const char* text) {
    size_t len = strlen(text ? text : "");
    char* copy = (char*)unicodoid_malloc(len + 1);
    if (!copy) return NULL;
    memcpy(copy, text ? text : "", len + 1);
    return copy;
}

xuic_umsg_t* xuic_umsg_open(const char* locale, const char* pattern, xuic_status_t* status) {
    xuic_umsg_t* formatter;
    if (!pattern) { if (status) *status = XUIC_ERR_INVALID_ARG; return NULL; }
    formatter = (xuic_umsg_t*)unicodoid_malloc(sizeof *formatter);
    if (!formatter) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    formatter->pattern = duplicate(pattern);
    formatter->locale = duplicate(locale ? locale : "");
    if (!formatter->pattern || !formatter->locale) {
        unicodoid_free(formatter->pattern);
        unicodoid_free(formatter->locale);
        unicodoid_free(formatter);
        if (status) *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    if (status) *status = XUIC_OK;
    return formatter;
}

void xuic_umsg_close(xuic_umsg_t* formatter) {
    if (!formatter) return;
    unicodoid_free(formatter->pattern);
    unicodoid_free(formatter->locale);
    unicodoid_free(formatter);
}

const char* xuic_umsg_pattern(const xuic_umsg_t* formatter) {
    return formatter ? formatter->pattern : "";
}

const char* xuic_umsg_locale(const xuic_umsg_t* formatter) {
    return formatter ? formatter->locale : "";
}

static size_t put_char(char* out, size_t cap, size_t pos, char c) {
    if (out && pos < cap) out[pos] = c;
    return pos + 1;
}

static size_t put_int(char* out, size_t cap, size_t pos, int64_t value) {
    char digits[24];
    int n = 0;
    uint64_t magnitude = (value < 0) ? (uint64_t)(-(value + 1)) + 1 : (uint64_t)value;
    if (value < 0) pos = put_char(out, cap, pos, '-');
    do {
        digits[n++] = (char)('0' + magnitude % 10u);
        magnitude /= 10u;
    } while (magnitude);
    while (n > 0) pos = put_char(out, cap, pos, digits[--n]);
    return pos;
}

xuic_status_t xuic_umsg_format(
    const xuic_umsg_t* formatter,
    const int64_t* args,
    size_t arg_count,
    char* out,
    size_t cap,
    size_t* out_len
) {
    const char* p;
    size_t pos = 0;
    bool quoted = false;
    if (!formatter || !out_len || (!args && arg_count > 0)) return XUIC_ERR_INVALID_ARG;
    p = formatter->pattern;
    while (*p) {
        if (*p == '\'') {
            if (p[1] == '\'') {
                pos = put_char(out, cap, pos, '\'');
                p += 2;
                continue;
            }
            quoted = !quoted;
            ++p;
            continue;
        }
        if (!quoted && *p == '{') {
            size_t index = 0;
            const char* q = p + 1;
            bool any = false;
            while (*q >= '0' && *q <= '9') {
                index = index * 10 + (size_t)(*q - '0');
                any = true;
                ++q;
            }
            if (*q == '}' && any) {
                if (index >= arg_count) return XUIC_ERR_INVALID_ARG;
                pos = put_int(out, cap, pos, args[index]);
                p = q + 1;
                continue;
            }
        }
        pos = put_char(out, cap, pos, *p);
        ++p;
    }
    *out_len = pos + 1;
    if (!out || cap < pos + 1) return XUIC_ERR_BUFFER_TOO_SMALL;
    out[pos] = '\0';
    return XUIC_OK;
}
