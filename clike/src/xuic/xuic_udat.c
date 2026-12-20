#include "xuic/xuic_udat.h"

#include "unicodoid/unicodoid_alloc.h"
#include "unicodoid/uts/uts35_cldr/cldr_dates.h"

#include <string.h>

struct xuic_udat {
    char* pattern;
    char calendar[32];
};

static const char kDefaultPattern[] = "yyyy-MM-dd HH:mm:ss";

xuic_udat_t* xuic_udat_open(const char* locale, const char* pattern, xuic_status_t* status) {
    xuic_udat_t* formatter;
    const char* source = pattern ? pattern : kDefaultPattern;
    const char* calendar;
    size_t len = strlen(source);
    formatter = (xuic_udat_t*)unicodoid_malloc(sizeof *formatter);
    if (!formatter) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    formatter->pattern = (char*)unicodoid_malloc(len + 1);
    if (!formatter->pattern) {
        unicodoid_free(formatter);
        if (status) *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    memcpy(formatter->pattern, source, len + 1);
    calendar = unicodoid_cldr_calendar(locale ? locale : "en");
    formatter->calendar[0] = '\0';
    if (calendar) {
        size_t n = strlen(calendar);
        if (n >= sizeof formatter->calendar) n = sizeof formatter->calendar - 1;
        memcpy(formatter->calendar, calendar, n);
        formatter->calendar[n] = '\0';
    }
    if (status) *status = XUIC_OK;
    return formatter;
}

void xuic_udat_close(xuic_udat_t* formatter) {
    if (!formatter) return;
    unicodoid_free(formatter->pattern);
    unicodoid_free(formatter);
}

const char* xuic_udat_pattern(const xuic_udat_t* formatter) {
    return formatter ? formatter->pattern : "";
}

const char* xuic_udat_calendar(const xuic_udat_t* formatter) {
    return formatter ? formatter->calendar : "";
}

static int32_t field_value(const xuic_udat_datetime_t* dt, char field) {
    switch (field) {
        case 'y': return dt->year;
        case 'M': return dt->month;
        case 'd': return dt->day;
        case 'H': return dt->hour;
        case 'm': return dt->minute;
        case 's': return dt->second;
        default: return 0;
    }
}

static size_t put_number(char* out, size_t cap, size_t pos, int32_t value, int width) {
    char digits[16];
    int n = 0;
    unsigned v = (value < 0) ? 0u : (unsigned)value;
    do {
        digits[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n < width) digits[n++] = '0';
    while (n > 0) {
        if (out && pos < cap) out[pos] = digits[--n];
        else --n;
        ++pos;
    }
    return pos;
}

xuic_status_t xuic_udat_format(
    const xuic_udat_t* formatter,
    const xuic_udat_datetime_t* datetime,
    char* out,
    size_t cap,
    size_t* out_len
) {
    const char* pattern;
    size_t pos = 0;
    bool quoted = false;
    if (!formatter || !datetime || !out_len) return XUIC_ERR_INVALID_ARG;
    pattern = formatter->pattern;
    while (*pattern) {
        char c = *pattern;
        if (c == '\'') {
            quoted = !quoted;
            ++pattern;
            continue;
        }
        if (!quoted && (c == 'y' || c == 'M' || c == 'd' || c == 'H' || c == 'm' || c == 's')) {
            int width = 0;
            while (pattern[width] == c) ++width;
            pos = put_number(out, cap, pos, field_value(datetime, c), width);
            pattern += width;
            continue;
        }
        if (out && pos < cap) out[pos] = c;
        ++pos;
        ++pattern;
    }
    *out_len = pos + 1;
    if (!out || cap < pos + 1) return XUIC_ERR_BUFFER_TOO_SMALL;
    out[pos] = '\0';
    return XUIC_OK;
}
