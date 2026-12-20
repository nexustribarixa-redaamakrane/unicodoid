#include "xuic/xuic_uchar.h"

static bool xuic_to_scalar(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    uint32_t* out,
    xuic_status_t* status
) {
    if (!status) return false;
    *status = XUIC_OK;
    if (!system || !out) {
        *status = XUIC_ERR_INVALID_ARG;
        return false;
    }
    if (!unicodoid_system_has_unicode_profile(system)) {
        *status = XUIC_ERR_UNSUPPORTED;
        return false;
    }
    if (system->unicode_profile->to_unicode(system->unicode_profile, ch, out)
            != UNICODOID_OK) {
        *status = XUIC_ERR_NOT_FOUND;
        return false;
    }
    return true;
}

static unicodoid_char64_t xuic_from_scalar(
    const unicodoid_system_t* system,
    uint32_t scalar,
    unicodoid_char64_t fallback
) {
    unicodoid_char64_t native = fallback;
    if (system->unicode_profile->from_unicode(system->unicode_profile, scalar, &native)
            != UNICODOID_OK) {
        return fallback;
    }
    return native;
}

int32_t xuic_uchar_general_category(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status
) {
    uint32_t cp = 0;
    if (!xuic_to_scalar(system, ch, &cp, status)) return 0;
    return (int32_t)unicodoid_unicode_general_category(cp);
}

bool xuic_uchar_is_alphabetic(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status
) {
    uint32_t cp = 0;
    if (!xuic_to_scalar(system, ch, &cp, status)) return false;
    return unicodoid_unicode_is_alphabetic(cp);
}

bool xuic_uchar_is_whitespace(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status
) {
    uint32_t cp = 0;
    if (!xuic_to_scalar(system, ch, &cp, status)) return false;
    return unicodoid_unicode_is_whitespace(cp);
}

unicodoid_char64_t xuic_uchar_toupper(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status
) {
    uint32_t cp = 0;
    if (!xuic_to_scalar(system, ch, &cp, status)) return ch;
    return xuic_from_scalar(system, unicodoid_unicode_to_uppercase(cp), ch);
}

unicodoid_char64_t xuic_uchar_tolower(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status
) {
    uint32_t cp = 0;
    if (!xuic_to_scalar(system, ch, &cp, status)) return ch;
    return xuic_from_scalar(system, unicodoid_unicode_to_lowercase(cp), ch);
}

int32_t xuic_uchar_combining_class(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status
) {
    uint32_t cp = 0;
    if (!xuic_to_scalar(system, ch, &cp, status)) return 0;
    return (int32_t)unicodoid_unicode_combining_class(cp);
}
