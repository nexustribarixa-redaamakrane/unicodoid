/**
 * XUIC first-slice tests: core registry, normalization and properties.
 */

#include "xuic/xuic_core.h"
#include "xuic/xuic_unorm2.h"
#include "xuic/xuic_uchar.h"
#include "xuic/xuic_uset.h"
#include "xuic/xuic_ucnv.h"
#include "xuic/xuic_ucol.h"
#include "xuic/xuic_ubrk.h"
#include "xuic/xuic_ures.h"
#include "xuic/xuic_unum.h"
#include "xuic/xuic_udat.h"
#include "xuic/xuic_umsg.h"
#include "xuic/xuic_ucal.h"
#include "xuic/xuic_uregex.h"
#include "xuic/xuic_uidna.h"
#include "xuic/xuic_uspoof.h"
#include "xuic/xuic_utrans.h"

#include "unicodoid/uts/uts46_idna_compat.h"

#include "unicodoid/unicodoid.h"

#include <stdio.h>
#include <string.h>

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                    \
    } while (0)

static int s_custom_opens = 0;

static void* custom_factory(
    const unicodoid_system_t* system,
    const void* options,
    xuic_status_t* status
) {
    (void)system;
    (void)options;
    ++s_custom_opens;
    if (status) *status = XUIC_OK;
    return (void*)&s_custom_opens;
}

int main(void) {
    xuic_status_t st = XUIC_OK;
    const unicodoid_system_t* utf8 = unicodoid_system_get_utf8();

    /* ---- core ---- */
    CHECK(strcmp(xuic_version(), "0.1.0") == 0);
    CHECK(strcmp(xuic_status_name(XUIC_ERR_NOT_FOUND), "not found") == 0);
    CHECK(strcmp(xuic_service_kind_name(XUIC_SERVICE_NORMALIZER), "normalizer") == 0);

    xuic_registry_reset();
    CHECK(xuic_registered_count() == 0);
    CHECK(xuic_register_service(XUIC_SERVICE_PROPERTY, "custom", custom_factory) == XUIC_OK);
    CHECK(xuic_registered_count() == 1);
    void* handle = xuic_open_service(XUIC_SERVICE_PROPERTY, "custom", utf8, NULL, &st);
    CHECK(st == XUIC_OK);
    CHECK(handle == (void*)&s_custom_opens);
    CHECK(s_custom_opens == 1);
    /* Re-registration replaces, it does not grow the registry. */
    CHECK(xuic_register_service(XUIC_SERVICE_PROPERTY, "custom", custom_factory) == XUIC_OK);
    CHECK(xuic_registered_count() == 1);
    xuic_registry_reset();
    CHECK(xuic_registered_count() == 0);

    /* The built-in property service is stateless: the handle is the system. */
    handle = xuic_open_service(XUIC_SERVICE_PROPERTY, NULL, utf8, NULL, &st);
    CHECK(st == XUIC_OK && handle == (void*)utf8);

    /* ---- normalization ---- */
    xuic_unorm2_options_t options = { UNICODOID_NORM_NFC };
    xuic_unorm2_t* normalizer = (xuic_unorm2_t*)xuic_open_service(
        XUIC_SERVICE_NORMALIZER, NULL, utf8, &options, &st);
    CHECK(st == XUIC_OK && normalizer != NULL);
    if (normalizer) {
        const unsigned char in[] = { 0x41, 0xCC, 0x81 }; /* A + combining acute */
        unsigned char out[8];
        size_t written = 0;
        CHECK(xuic_unorm2_normalize(normalizer, in, sizeof in, out, sizeof out,
                                    &written) == XUIC_OK);
        CHECK(written == 2 && out[0] == 0xC3 && out[1] == 0x81);
        CHECK(xuic_unorm2_is_normalized(normalizer, out, written));
        CHECK(!xuic_unorm2_is_normalized(normalizer, in, sizeof in));
        CHECK(xuic_unorm2_normalize(normalizer, in, sizeof in, out, 1, &written)
              == XUIC_ERR_BUFFER_TOO_SMALL);
        CHECK(written == 2);
        CHECK(xuic_unorm2_form(normalizer) == UNICODOID_NORM_NFC);
        CHECK(xuic_unorm2_system(normalizer) == utf8);
        xuic_close_service(XUIC_SERVICE_NORMALIZER, normalizer);
    }

    CHECK(xuic_open_service(XUIC_SERVICE_NORMALIZER, NULL, utf8, NULL, &st) == NULL);
    CHECK(st == XUIC_ERR_INVALID_ARG);
    CHECK(xuic_open_service(XUIC_SERVICE_COLLATOR, NULL, utf8, NULL, &st) == NULL);
    CHECK(st == XUIC_ERR_UNSUPPORTED);

    CHECK(xuic_unorm2_open(unicodoid_system_get_custom_conlang(), UNICODOID_NORM_NFC,
                           &st) == NULL);
    CHECK(st == XUIC_ERR_UNSUPPORTED);
    CHECK(xuic_unorm2_open(utf8, UNICODOID_NORM_CUSTOM, &st) == NULL);
    CHECK(st == XUIC_ERR_UNSUPPORTED);

    /* ---- properties ---- */
    CHECK(xuic_uchar_general_category(utf8, 'A', &st) == UNICODOID_CAT_UPPERCASE_LETTER);
    CHECK(xuic_uchar_is_alphabetic(utf8, 'A', &st));
    CHECK(!xuic_uchar_is_whitespace(utf8, 'A', &st));
    CHECK(xuic_uchar_is_whitespace(utf8, ' ', &st));
    CHECK(xuic_uchar_toupper(utf8, 'a', &st) == 'A');
    CHECK(xuic_uchar_tolower(utf8, 'A', &st) == 'a');
    CHECK(xuic_uchar_combining_class(utf8, 0x0301, &st) == 230);

    /* Values outside the system's Unicode profile. */
    CHECK(xuic_uchar_general_category(utf8, 0x110000, &st) == 0);
    CHECK(st == XUIC_ERR_NOT_FOUND);
    CHECK(xuic_uchar_general_category(unicodoid_system_get_custom_conlang(), 'A', &st) == 0);
    CHECK(st == XUIC_ERR_UNSUPPORTED);

    /* ---- sets ---- */
    {
        xuic_uset_t* set = xuic_uset_open(&st);
        CHECK(set != NULL && st == XUIC_OK);
        CHECK(xuic_uset_add(set, 0x41) == XUIC_OK);
        CHECK(xuic_uset_add_range(set, 0x110000, 0x11FFFF) == XUIC_OK);
        CHECK(xuic_uset_contains(set, 0x41));
        CHECK(xuic_uset_contains(set, 0x110005));
        CHECK(!xuic_uset_contains(set, 0x42));
        CHECK(xuic_uset_range_count(set) == 2);
        CHECK(xuic_uset_size(set) == 1 + 0x10000);
        CHECK(xuic_uset_add(set, 0x42) == XUIC_OK);
        CHECK(xuic_uset_add_range(set, 0x43, 0x100) == XUIC_OK);
        CHECK(xuic_uset_range_count(set) == 2);
        CHECK(xuic_uset_add_range(set, 0x10FFFF, 0x10FFFF) == XUIC_OK);
        CHECK(xuic_uset_range_count(set) == 2); /* adjacent to 0x110000 */
        CHECK(xuic_uset_remove_range(set, 0x110000, 0x11000F) == XUIC_OK);
        CHECK(!xuic_uset_contains(set, 0x110000));
        CHECK(xuic_uset_contains(set, 0x110010));
        CHECK(xuic_uset_add_range(set, UINT64_MAX, UINT64_MAX) == XUIC_OK);
        CHECK(xuic_uset_contains(set, UINT64_MAX));
        xuic_uset_close(set);
    }

    /* ---- converter ---- */
    {
        xuic_ucnv_options_t options = xuic_ucnv_options_default();
        const unicodoid_system_t* utf16 = unicodoid_system_get_utf16le();
        xuic_ucnv_t* forward = xuic_ucnv_open(utf8, utf16, &options, &st);
        CHECK(forward != NULL && st == XUIC_OK);
        if (forward) {
            const unsigned char text[] = { 0x41, 0xE5, 0xAD, 0x97 };
            unsigned char out[8];
            size_t written = 0;
            CHECK(xuic_ucnv_convert(forward, text, sizeof text, out, sizeof out,
                                    &written) == XUIC_OK);
            CHECK(written == 4);
            CHECK(out[0] == 0x41 && out[1] == 0x00 && out[2] == 0x57 && out[3] == 0x5B);
            CHECK(xuic_ucnv_from(forward) == utf8);
            CHECK(xuic_ucnv_to(forward) == utf16);

            xuic_ucnv_t* reverse = xuic_ucnv_open(utf16, utf8, &options, &st);
            unsigned char back[8];
            size_t back_len = 0;
            CHECK(reverse != NULL);
            CHECK(xuic_ucnv_convert(reverse, out, written, back, sizeof back,
                                    &back_len) == XUIC_OK);
            CHECK(back_len == sizeof text && memcmp(back, text, back_len) == 0);
            xuic_ucnv_close(reverse);
            xuic_ucnv_close(forward);
        }
        /* Unmappable input under the strict policy. */
        xuic_ucnv_t* to_ascii = xuic_ucnv_open(utf8, unicodoid_system_get_ascii(),
                                               &options, &st);
        const unsigned char accent[] = { 0xC3, 0xA9 };
        unsigned char small[4];
        size_t n = 0;
        CHECK(to_ascii != NULL);
        CHECK(xuic_ucnv_convert(to_ascii, accent, sizeof accent, small, sizeof small,
                                &n) == XUIC_ERR_NOT_FOUND);
        xuic_ucnv_close(to_ascii);
    }

    /* ---- collation ---- */
    {
        xuic_ucol_t* coll = xuic_ucol_open(utf8, NULL, &st);
        CHECK(coll != NULL && st == XUIC_OK);
        if (coll) {
            const char a[] = "a";
            const char b[] = "b";
            CHECK(xuic_ucol_compare(coll, a, 1, b, 1, &st) < 0);
            CHECK(xuic_ucol_compare(coll, a, 1, a, 1, &st) == 0);
            uint8_t key_a[32];
            uint8_t key_b[32];
            size_t ka = 0;
            size_t kb = 0;
            CHECK(xuic_ucol_sort_key(coll, a, 1, key_a, sizeof key_a, &ka) == XUIC_OK);
            CHECK(xuic_ucol_sort_key(coll, b, 1, key_b, sizeof key_b, &kb) == XUIC_OK);
            CHECK(memcmp(key_a, key_b, ka < kb ? ka : kb) < 0);
            xuic_ucol_close(coll);
        }
        CHECK(xuic_ucol_open(unicodoid_system_get_custom_conlang(), NULL, &st) == NULL);
        CHECK(st == XUIC_ERR_UNSUPPORTED);
    }

    /* ---- break iteration ---- */
    {
        const char text[] = "ab cd";
        xuic_ubrk_t* iterator = xuic_ubrk_open(utf8, UNICODOID_BOUNDARY_WORD, text, 5, &st);
        CHECK(iterator != NULL && st == XUIC_OK);
        if (iterator) {
            unicodoid_segment_t segment;
            int segments = 0;
            CHECK(xuic_ubrk_type(iterator) == UNICODOID_BOUNDARY_WORD);
            while (xuic_ubrk_next(iterator, &segment)) ++segments;
            CHECK(segments > 0);
            xuic_ubrk_close(iterator);
        }
    }

    /* ---- resource bundles ---- */
    {
        xuic_ures_t* bundle = xuic_ures_open(&st);
        CHECK(bundle != NULL && st == XUIC_OK);
        CHECK(xuic_ures_put_string(bundle, "locale", "en-US") == XUIC_OK);
        CHECK(xuic_ures_put_int(bundle, "version", 18) == XUIC_OK);
        CHECK(xuic_ures_put_string(bundle, "locale", "fr-FR") == XUIC_OK); /* replace */
        CHECK(xuic_ures_count(bundle) == 2);
        CHECK(strcmp(xuic_ures_get_string(bundle, "locale", "?"), "fr-FR") == 0);
        CHECK(strcmp(xuic_ures_get_string(bundle, "missing", "?"), "?") == 0);
        int64_t number = 0;
        CHECK(xuic_ures_get_int(bundle, "version", &number) && number == 18);
        CHECK(!xuic_ures_get_int(bundle, "locale", &number));
        CHECK(xuic_ures_type(bundle, "locale") == XUIC_URES_STRING);
        CHECK(xuic_ures_type(bundle, "missing") == XUIC_URES_NONE);
        xuic_ures_close(bundle);
    }

    /* ---- number formatting ---- */
    {
        xuic_unum_t* formatter = xuic_unum_open("en", &st);
        char text[64];
        size_t written = 0;
        CHECK(formatter != NULL && st == XUIC_OK);
        CHECK(strcmp(xuic_unum_group_separator(formatter), ",") == 0);
        CHECK(strcmp(xuic_unum_decimal_separator(formatter), ".") == 0);
        CHECK(xuic_unum_format_int64(formatter, 1234567, text, sizeof text,
                                     &written) == XUIC_OK);
        CHECK(strcmp(text, "1,234,567") == 0);
        CHECK(xuic_unum_format_int64(formatter, -42, text, sizeof text,
                                     &written) == XUIC_OK);
        CHECK(strcmp(text, "-42") == 0);
        CHECK(xuic_unum_format_int64(formatter, 0, text, sizeof text,
                                     &written) == XUIC_OK);
        CHECK(strcmp(text, "0") == 0);
        CHECK(xuic_unum_format_int64(formatter, 1234567, text, 4,
                                     &written) == XUIC_ERR_BUFFER_TOO_SMALL);
        CHECK(written >= 10);
        xuic_unum_close(formatter);
        formatter = xuic_unum_open(NULL, &st);
        CHECK(formatter != NULL && st == XUIC_OK);
        xuic_unum_close(formatter);
    }

    /* ---- date formatting ---- */
    {
        xuic_udat_t* formatter = xuic_udat_open("en", "yyyy-MM-dd", &st);
        xuic_udat_datetime_t dt = { 2026, 12, 20, 13, 45, 7 };
        char text[64];
        size_t written = 0;
        CHECK(formatter != NULL && st == XUIC_OK);
        CHECK(strcmp(xuic_udat_pattern(formatter), "yyyy-MM-dd") == 0);
        CHECK(xuic_udat_calendar(formatter) != NULL);
        CHECK(xuic_udat_format(formatter, &dt, text, sizeof text, &written) == XUIC_OK);
        CHECK(strcmp(text, "2026-12-20") == 0);
        CHECK(xuic_udat_format(formatter, &dt, text, 4,
                               &written) == XUIC_ERR_BUFFER_TOO_SMALL);
        CHECK(written == 11);
        xuic_udat_close(formatter);
        formatter = xuic_udat_open(NULL, NULL, &st);
        CHECK(formatter != NULL && st == XUIC_OK);
        CHECK(xuic_udat_format(formatter, &dt, text, sizeof text, &written) == XUIC_OK);
        CHECK(strcmp(text, "2026-12-20 13:45:07") == 0);
        xuic_udat_close(formatter);
    }

    /* ---- message formatting ---- */
    {
        xuic_umsg_t* message = xuic_umsg_open("en", "Hello {0}, you have {1} items", &st);
        const int64_t args[2] = { 42, 3 };
        char text[64];
        size_t written = 0;
        CHECK(message != NULL && st == XUIC_OK);
        CHECK(strcmp(xuic_umsg_locale(message), "en") == 0);
        CHECK(xuic_umsg_format(message, args, 2, text, sizeof text, &written) == XUIC_OK);
        CHECK(strcmp(text, "Hello 42, you have 3 items") == 0);
        CHECK(xuic_umsg_format(message, args, 1, text, sizeof text,
                               &written) == XUIC_ERR_INVALID_ARG);
        xuic_umsg_close(message);

        message = xuic_umsg_open("en", "'{0}' and {0}", &st);
        CHECK(message != NULL);
        const int64_t one = 7;
        CHECK(xuic_umsg_format(message, &one, 1, text, sizeof text, &written) == XUIC_OK);
        CHECK(strcmp(text, "{0} and 7") == 0);
        xuic_umsg_close(message);
    }

    /* ---- calendar ---- */
    {
        xuic_ucal_t* calendar = xuic_ucal_open("en", &st);
        CHECK(calendar != NULL && st == XUIC_OK);
        CHECK(xuic_ucal_calendar(calendar) != NULL);
        CHECK(xuic_ucal_first_day_of_week(calendar) >= 0);
        CHECK(xuic_ucal_first_day_of_week(calendar) <= 6);
        CHECK(xuic_ucal_month_count(calendar) == 12);
        CHECK(xuic_ucal_days_in_month(calendar, 2, false) == 28);
        CHECK(xuic_ucal_days_in_month(calendar, 2, true) == 29);
        xuic_ucal_close(calendar);
    }

    /* ---- regex property escapes ---- */
    {
        xuic_uregex_t* regex = xuic_uregex_open("\\p{Lu}", &st);
        CHECK(regex != NULL && st == XUIC_OK);
        CHECK(strcmp(xuic_uregex_pattern(regex), "\\p{Lu}") == 0);
        CHECK(xuic_uregex_matches(regex, utf8, 'A', &st));
        CHECK(!xuic_uregex_matches(regex, utf8, 'a', &st));
        xuic_uregex_close(regex);
        regex = xuic_uregex_open("not an escape", &st);
        CHECK(regex == NULL && st == XUIC_ERR_INVALID_ARG);
        regex = xuic_uregex_open("\\P{Lu}", &st);
        CHECK(regex != NULL);
        CHECK(xuic_uregex_matches(regex, utf8, 'a', &st));
        CHECK(!xuic_uregex_matches(regex, utf8, 'A', &st));
        CHECK(!xuic_uregex_matches(regex, utf8, 0x110000, &st));
        CHECK(st == XUIC_ERR_NOT_FOUND);
        xuic_uregex_close(regex);
    }

    /* ---- IDNA ---- */
    {
        xuic_uidna_t* idna = xuic_uidna_open(&st);
        const uint32_t label[] = { 'a', 'b', 'c' };
        uint32_t mapped[16];
        size_t mapped_len = 0;
        xuic_uidna_info_t info;
        CHECK(idna != NULL && st == XUIC_OK);
        CHECK(xuic_uidna_disposition(idna, 'A') == UNICODOID_UTS46_MAPPED);
        CHECK(xuic_uidna_disposition(idna, 0x110000) == UNICODOID_UTS46_DISALLOWED);
        CHECK(xuic_uidna_map_label(idna, label, 3, mapped, 16, &mapped_len) == XUIC_OK);
        CHECK(mapped_len == 3 && mapped[0] == 'a');
        CHECK(xuic_uidna_label_info(idna, label, 3, &info) == XUIC_OK);
        CHECK(info.valid);
        CHECK(info.mapped_length == mapped_len);
        xuic_uidna_close(idna);
    }

    /* ---- spoof / confusables ---- */
    {
        xuic_uspoof_t* checker = xuic_uspoof_open(&st);
        const uint32_t one[1] = { 'l' };
        const uint32_t other[1] = { '1' };
        uint32_t skeleton[8];
        size_t need;
        CHECK(checker != NULL && st == XUIC_OK);
        CHECK(xuic_uspoof_are_confusable(checker, one, 1, one, 1));
        need = xuic_uspoof_skeleton(checker, one, 1, NULL, 0);
        CHECK(need > 0);
        CHECK(xuic_uspoof_skeleton(checker, one, 1, skeleton, 8) == need);
        xuic_uspoof_close(checker);
    }

    /* ---- transliteration ---- */
    {
        xuic_utrans_t* tr = xuic_utrans_open("Any-Null", &st);
        const uint32_t cafe[] = { 'c', 'a', 'f', 0xE9 };
        const uint32_t e_acute_to_e[] = { 'e' };
        uint32_t out[8];
        size_t written = 0;
        CHECK(tr != NULL && st == XUIC_OK);
        CHECK(strcmp(xuic_utrans_id(tr), "Any-Null") == 0);
        CHECK(xuic_utrans_transliterate(tr, cafe, 4, out, 8, &written) == XUIC_OK);
        CHECK(written == 4 && out[3] == 0xE9);
        CHECK(xuic_utrans_add_rule(tr, 0xE9, e_acute_to_e, 1) == XUIC_OK);
        CHECK(xuic_utrans_rule_count(tr) == 1);
        CHECK(xuic_utrans_transliterate(tr, cafe, 4, out, 8, &written) == XUIC_OK);
        CHECK(written == 4 && out[3] == 'e');
        CHECK(xuic_utrans_transliterate(tr, cafe, 4, out, 2,
                                        &written) == XUIC_ERR_BUFFER_TOO_SMALL);
        CHECK(written == 4);
        xuic_utrans_close(tr);
    }

    if (g_failures == 0) {
        printf("xuic: %d checks passed\n", g_checks);
        return 0;
    }
    printf("xuic: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
