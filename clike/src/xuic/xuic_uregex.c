#include "xuic/xuic_uregex.h"

#include "unicodoid/unicodoid_alloc.h"
#include "unicodoid/uts/uts18_regex.h"

#include <string.h>

struct xuic_uregex {
    char* pattern;
};

xuic_uregex_t* xuic_uregex_open(const char* pattern, xuic_status_t* status) {
    xuic_uregex_t* regex;
    size_t len;
    if (!pattern) { if (status) *status = XUIC_ERR_INVALID_ARG; return NULL; }
    if (!unicodoid_uts18_is_valid_escape(pattern)) {
        if (status) *status = XUIC_ERR_INVALID_ARG;
        return NULL;
    }
    len = strlen(pattern);
    regex = (xuic_uregex_t*)unicodoid_malloc(sizeof *regex);
    if (!regex) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    regex->pattern = (char*)unicodoid_malloc(len + 1);
    if (!regex->pattern) {
        unicodoid_free(regex);
        if (status) *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    memcpy(regex->pattern, pattern, len + 1);
    if (status) *status = XUIC_OK;
    return regex;
}

void xuic_uregex_close(xuic_uregex_t* regex) {
    if (!regex) return;
    unicodoid_free(regex->pattern);
    unicodoid_free(regex);
}

const char* xuic_uregex_pattern(const xuic_uregex_t* regex) {
    return regex ? regex->pattern : "";
}

bool xuic_uregex_matches(
    const xuic_uregex_t* regex,
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status
) {
    uint32_t scalar = 0;
    int kind;
    if (!status) return false;
    *status = XUIC_OK;
    if (!regex || !system) { *status = XUIC_ERR_INVALID_ARG; return false; }
    if (!unicodoid_system_has_unicode_profile(system)) {
        *status = XUIC_ERR_UNSUPPORTED;
        return false;
    }
    if (system->unicode_profile->to_unicode(system->unicode_profile, ch, &scalar)
            != UNICODOID_OK) {
        *status = XUIC_ERR_NOT_FOUND;
        return false;
    }
    kind = unicodoid_uts18_property_match(regex->pattern, scalar);
    if (kind == UNICODOID_UTS18_INVALID) {
        *status = XUIC_ERR_INVALID_ARG;
        return false;
    }
    return kind != UNICODOID_UTS18_NONE;
}
