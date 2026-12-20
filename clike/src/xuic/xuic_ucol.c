#include "xuic/xuic_ucol.h"

#include "unicodoid/unicodoid_alloc.h"
#include "unicodoid/unicodoid_string.h"

struct xuic_ucol {
    const unicodoid_system_t* system;
    unicodoid_collation_options_t options;
};

xuic_ucol_t* xuic_ucol_open(
    const unicodoid_system_t* system,
    const unicodoid_collation_options_t* options,
    xuic_status_t* status
) {
    xuic_ucol_t* collator;
    if (!status) return NULL;
    *status = XUIC_OK;
    if (!system || !unicodoid_system_has_unicode_profile(system)) {
        *status = XUIC_ERR_UNSUPPORTED;
        return NULL;
    }
    collator = (xuic_ucol_t*)unicodoid_malloc(sizeof *collator);
    if (!collator) { *status = XUIC_ERR_ALLOCATION; return NULL; }
    collator->system = system;
    collator->options = options ? *options : unicodoid_collation_options_default();
    return collator;
}

void xuic_ucol_close(xuic_ucol_t* collator) {
    unicodoid_free(collator);
}

static xuic_status_t load(
    const xuic_ucol_t* collator,
    const void* data, size_t len,
    unicodoid_string_t* out
) {
    if (!collator || (!data && len > 0)) return XUIC_ERR_INVALID_ARG;
    if (unicodoid_string_from_slice(out, collator->system, data, len) != UNICODOID_OK) {
        return XUIC_ERR_INVALID_ARG;
    }
    return XUIC_OK;
}

int32_t xuic_ucol_compare(
    const xuic_ucol_t* collator,
    const void* a, size_t a_len,
    const void* b, size_t b_len,
    xuic_status_t* status
) {
    unicodoid_string_t sa;
    unicodoid_string_t sb;
    int result;
    if (!status) return 0;
    *status = load(collator, a, a_len, &sa);
    if (*status != XUIC_OK) return 0;
    *status = load(collator, b, b_len, &sb);
    if (*status != XUIC_OK) { unicodoid_string_free(&sa); return 0; }
    result = unicodoid_collate(&sa, &sb, &collator->options);
    unicodoid_string_free(&sa);
    unicodoid_string_free(&sb);
    return (int32_t)result;
}

xuic_status_t xuic_ucol_sort_key(
    const xuic_ucol_t* collator,
    const void* in, size_t in_len,
    uint8_t* out, size_t cap, size_t* out_len
) {
    unicodoid_string_t str;
    unicodoid_status_t st;
    xuic_status_t xs;
    if (!out_len) return XUIC_ERR_INVALID_ARG;
    xs = load(collator, in, in_len, &str);
    if (xs != XUIC_OK) return xs;
    st = unicodoid_collation_sort_key(&str, &collator->options, out, cap, out_len);
    unicodoid_string_free(&str);
    switch (st) {
        case UNICODOID_OK: return XUIC_OK;
        case UNICODOID_ERR_BUFFER_TOO_SMALL: return XUIC_ERR_BUFFER_TOO_SMALL;
        default: return XUIC_ERR_INTERNAL;
    }
}
