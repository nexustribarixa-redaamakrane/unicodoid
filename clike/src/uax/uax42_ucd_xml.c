#include "unicodoid/uax/uax42_ucd_xml.h"
#include "unicodoid/unicodoid_ucd.h"

#include <string.h>

const char* unicodoid_uax42_format(void) { return "UCDxml"; }

int unicodoid_uax42_is_representable(uint32_t cp) {
    return (cp <= 0x10FFFF && !(cp >= 0xD800 && cp <= 0xDFFF)) ? 1 : 0;
}

static size_t append_text(char* out, size_t cap, size_t pos, const char* text) {
    while (*text) {
        if (out && pos < cap) out[pos] = *text;
        ++pos;
        ++text;
    }
    return pos;
}

static size_t append_hex(char* out, size_t cap, size_t pos, uint32_t value, int min_digits) {
    char digits[8];
    int n = 0;
    if (value == 0) digits[n++] = '0';
    while (value) {
        unsigned d = value & 0xFu;
        digits[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
        value >>= 4;
    }
    while (n < min_digits) digits[n++] = '0';
    while (n > 0) {
        if (out && pos < cap) out[pos] = digits[--n];
        else --n;
        ++pos;
    }
    return pos;
}

static size_t append_decimal(char* out, size_t cap, size_t pos, int value) {
    char digits[12];
    int n = 0;
    unsigned v = (value < 0) ? 0u : (unsigned)value;
    if (v == 0) digits[n++] = '0';
    while (v) {
        digits[n++] = (char)('0' + v % 10u);
        v /= 10u;
    }
    while (n > 0) {
        if (out && pos < cap) out[pos] = digits[--n];
        else --n;
        ++pos;
    }
    return pos;
}

size_t unicodoid_uax42_char_record(uint32_t cp, char* out, size_t cap) {
    const char* gc = unicodoid_ucd_general_category_name(unicodoid_ucd_general_category(cp));
    const char* bc = unicodoid_ucd_bidi_class_name(unicodoid_ucd_bidi_class(cp));
    const char* ea = unicodoid_ucd_east_asian_width_name(unicodoid_ucd_east_asian_width(cp));
    const char* lb = unicodoid_ucd_line_break_name(unicodoid_ucd_line_break(cp));
    const char* sc = unicodoid_ucd_script_name(unicodoid_ucd_script(cp));
    int ccc = unicodoid_ucd_canonical_combining_class(cp);
    size_t pos = 0;
    pos = append_text(out, cap, pos, "<char cp=\"");
    pos = append_hex(out, cap, pos, cp, 4);
    pos = append_text(out, cap, pos, "\" GC=\"");
    pos = append_text(out, cap, pos, gc ? gc : "");
    pos = append_text(out, cap, pos, "\" Bidi_C=\"");
    pos = append_text(out, cap, pos, bc ? bc : "");
    pos = append_text(out, cap, pos, "\" EA=\"");
    pos = append_text(out, cap, pos, ea ? ea : "");
    pos = append_text(out, cap, pos, "\" LB=\"");
    pos = append_text(out, cap, pos, lb ? lb : "");
    pos = append_text(out, cap, pos, "\" sc=\"");
    pos = append_text(out, cap, pos, sc ? sc : "");
    pos = append_text(out, cap, pos, "\" ccc=\"");
    pos = append_decimal(out, cap, pos, ccc);
    pos = append_text(out, cap, pos, "\"/>\n");
    if (out && pos < cap) out[pos] = '\0';
    return pos;
}
