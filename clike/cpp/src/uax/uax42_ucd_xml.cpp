#include "unicodoid/uax/uax42_ucd_xml.hpp"
#include "unicodoid/unicodoid_ucd.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace unicodoid {
namespace uax42 {

namespace {

void append_hex(std::string& out, uint32_t value, int min_digits) {
    static const char kHex[] = "0123456789ABCDEF";
    char digits[8];
    int n = 0;
    if (value == 0) digits[n++] = '0';
    while (value) {
        digits[n++] = kHex[value & 0xFu];
        value >>= 4;
    }
    while (n < min_digits) digits[n++] = '0';
    while (n > 0) out.push_back(digits[--n]);
}

void append_text(std::string& out, const char* text) {
    if (text) out.append(text);
}

} // namespace

std::string_view format() { return "UCDxml"; }

bool is_representable(uint32_t cp) {
    return cp <= 0x10FFFF && !(cp >= 0xD800 && cp <= 0xDFFF);
}

std::string char_record(uint32_t cp) {
    const char* gc =
        unicodoid_ucd_general_category_name(unicodoid_ucd_general_category(cp));
    const char* bc =
        unicodoid_ucd_bidi_class_name(unicodoid_ucd_bidi_class(cp));
    const char* ea =
        unicodoid_ucd_east_asian_width_name(unicodoid_ucd_east_asian_width(cp));
    const char* lb =
        unicodoid_ucd_line_break_name(unicodoid_ucd_line_break(cp));
    const char* sc = unicodoid_ucd_script_name(unicodoid_ucd_script(cp));
    const int ccc = unicodoid_ucd_canonical_combining_class(cp);

    std::string out;
    out.reserve(160);
    append_text(out, "<char cp=\"");
    append_hex(out, cp, 4);
    append_text(out, "\" GC=\"");
    append_text(out, gc);
    append_text(out, "\" Bidi_C=\"");
    append_text(out, bc);
    append_text(out, "\" EA=\"");
    append_text(out, ea);
    append_text(out, "\" LB=\"");
    append_text(out, lb);
    append_text(out, "\" sc=\"");
    append_text(out, sc);
    append_text(out, "\" ccc=\"");
    out.append(std::to_string(ccc));
    append_text(out, "\"/>\n");
    return out;
}

} // namespace uax42
} // namespace unicodoid
