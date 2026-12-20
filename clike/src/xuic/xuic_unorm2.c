#include "xuic/xuic_unorm2.h"

#include "unicodoid/unicodoid_alloc.h"

struct xuic_unorm2 {
    const unicodoid_system_t* system;
    unicodoid_norm_form_t form;
};

static xuic_status_t xuic_map_status(unicodoid_status_t st) {
    switch (st) {
        case UNICODOID_OK: return XUIC_OK;
        case UNICODOID_ERR_BUFFER_TOO_SMALL: return XUIC_ERR_BUFFER_TOO_SMALL;
        case UNICODOID_ERR_UNSUPPORTED: return XUIC_ERR_UNSUPPORTED;
        case UNICODOID_ERR_INVALID_PARAM: return XUIC_ERR_INVALID_ARG;
        case UNICODOID_ERR_ALLOCATION_FAILED: return XUIC_ERR_ALLOCATION;
        case UNICODOID_ERR_INVALID_CODE_UNIT:
        case UNICODOID_ERR_INCOMPLETE_SEQUENCE: return XUIC_ERR_INVALID_ARG;
        default: return XUIC_ERR_INTERNAL;
    }
}

xuic_unorm2_t* xuic_unorm2_open(
    const unicodoid_system_t* system,
    unicodoid_norm_form_t form,
    xuic_status_t* status
) {
    xuic_unorm2_t* normalizer;
    if (!status) return NULL;
    *status = XUIC_OK;
    if (!system) {
        *status = XUIC_ERR_INVALID_ARG;
        return NULL;
    }
    if (form == UNICODOID_NORM_CUSTOM) {
        *status = XUIC_ERR_UNSUPPORTED;
        return NULL;
    }
    if (!unicodoid_system_has_unicode_profile(system)) {
        *status = XUIC_ERR_UNSUPPORTED;
        return NULL;
    }
    normalizer = (xuic_unorm2_t*)unicodoid_malloc(sizeof *normalizer);
    if (!normalizer) {
        *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    normalizer->system = system;
    normalizer->form = form;
    return normalizer;
}

void xuic_unorm2_close(xuic_unorm2_t* normalizer) {
    unicodoid_free(normalizer);
}

xuic_status_t xuic_unorm2_normalize(
    const xuic_unorm2_t* normalizer,
    const void* in,
    size_t in_len,
    void* out,
    size_t out_cap,
    size_t* out_len
) {
    size_t written = 0;
    unicodoid_status_t st;
    if (!normalizer || !out_len || (!in && in_len > 0)) return XUIC_ERR_INVALID_ARG;
    st = unicodoid_normalize(normalizer->system, in, in_len, normalizer->form,
                             out, out_cap, &written);
    *out_len = written;
    return xuic_map_status(st);
}

bool xuic_unorm2_is_normalized(
    const xuic_unorm2_t* normalizer,
    const void* in,
    size_t in_len
) {
    if (!normalizer || (!in && in_len > 0)) return false;
    return unicodoid_is_normalized(normalizer->system, in, in_len, normalizer->form);
}

unicodoid_norm_form_t xuic_unorm2_form(const xuic_unorm2_t* normalizer) {
    return normalizer ? normalizer->form : UNICODOID_NORM_NFC;
}

const unicodoid_system_t* xuic_unorm2_system(const xuic_unorm2_t* normalizer) {
    return normalizer ? normalizer->system : NULL;
}
