/**
 * XUIC first-slice tests: core registry, normalization and properties.
 */

#include "xuic/xuic_core.h"
#include "xuic/xuic_unorm2.h"
#include "xuic/xuic_uchar.h"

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

    if (g_failures == 0) {
        printf("xuic: %d checks passed\n", g_checks);
        return 0;
    }
    printf("xuic: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
