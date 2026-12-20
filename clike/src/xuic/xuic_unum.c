#include "xuic/xuic_unum.h"

#include "unicodoid/unicodoid_alloc.h"
#include "unicodoid/uts/uts35_cldr/cldr_numbers.h"

#include <string.h>

struct xuic_unum {
    unicodoid_cldr_number_symbols_t symbols;
};

xuic_unum_t* xuic_unum_open(const char* region, xuic_status_t* status) {
    xuic_unum_t* formatter = (xuic_unum_t*)unicodoid_malloc(sizeof *formatter);
    if (!formatter) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    unicodoid_cldr_number_symbols(region, &formatter->symbols);
    if (status) *status = XUIC_OK;
    return formatter;
}

void xuic_unum_close(xuic_unum_t* formatter) {
    unicodoid_free(formatter);
}

const char* xuic_unum_group_separator(const xuic_unum_t* formatter) {
    return formatter ? formatter->symbols.group : "";
}

const char* xuic_unum_decimal_separator(const xuic_unum_t* formatter) {
    return formatter ? formatter->symbols.decimal : "";
}

const char* xuic_unum_minus_sign(const xuic_unum_t* formatter) {
    return formatter ? formatter->symbols.minus : "";
}

xuic_status_t xuic_unum_format_int64(
    const xuic_unum_t* formatter,
    int64_t value,
    char* out,
    size_t cap,
    size_t* out_len
) {
    char digits[24];
    char tmp[96];
    int n = 0;
    size_t o = 0;
    uint64_t magnitude;
    if (!formatter || !out_len) return XUIC_ERR_INVALID_ARG;

    magnitude = (value < 0) ? (uint64_t)(-(value + 1)) + 1 : (uint64_t)value;
    do {
        digits[n++] = (char)('0' + (magnitude % 10u));
        magnitude /= 10u;
    } while (magnitude);

    if (value < 0) {
        const char* minus = formatter->symbols.minus;
        while (*minus) tmp[o++] = *minus++;
    }
    for (int i = n - 1; i >= 0; --i) {
        tmp[o++] = digits[i];
        if (i > 0 && i % 3 == 0) {
            const char* group = formatter->symbols.group;
            while (*group) tmp[o++] = *group++;
        }
    }
    tmp[o] = '\0';
    *out_len = o + 1;
    if (!out || cap < o + 1) return XUIC_ERR_BUFFER_TOO_SMALL;
    memcpy(out, tmp, o + 1);
    return XUIC_OK;
}
