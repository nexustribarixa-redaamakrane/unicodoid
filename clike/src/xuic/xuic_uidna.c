#include "xuic/xuic_uidna.h"

#include "unicodoid/unicodoid_alloc.h"
#include "unicodoid/uts/uts46_idna_compat.h"

#include <string.h>

struct xuic_uidna {
    int reserved;
};

xuic_uidna_t* xuic_uidna_open(xuic_status_t* status) {
    xuic_uidna_t* idna = (xuic_uidna_t*)unicodoid_malloc(sizeof *idna);
    if (!idna) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    idna->reserved = 0;
    if (status) *status = XUIC_OK;
    return idna;
}

void xuic_uidna_close(xuic_uidna_t* idna) {
    unicodoid_free(idna);
}

int xuic_uidna_disposition(const xuic_uidna_t* idna, uint32_t cp) {
    (void)idna;
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
        return (int)UNICODOID_UTS46_DISALLOWED;
    }
    return unicodoid_uts46_disposition(cp);
}

xuic_status_t xuic_uidna_map_label(
    const xuic_uidna_t* idna,
    const uint32_t* in, size_t in_len,
    uint32_t* out, size_t cap, size_t* out_len
) {
    size_t required;
    (void)idna;
    if ((!in && in_len > 0) || !out_len) return XUIC_ERR_INVALID_ARG;
    if (out && cap > 0) {
        required = unicodoid_uts46_map(in, in_len, out, cap);
        *out_len = required;
        return (required > cap) ? XUIC_ERR_BUFFER_TOO_SMALL : XUIC_OK;
    }
    {
        uint32_t scratch[64];
        required = unicodoid_uts46_map(in, in_len, scratch, 64);
        *out_len = required;
        return (required > 64) ? XUIC_ERR_BUFFER_TOO_SMALL : XUIC_OK;
    }
}

xuic_status_t xuic_uidna_label_info(
    const xuic_uidna_t* idna,
    const uint32_t* label, size_t label_len,
    xuic_uidna_info_t* out
) {
    uint32_t mapped[256];
    size_t required;
    if ((!label && label_len > 0) || !out) return XUIC_ERR_INVALID_ARG;
    required = unicodoid_uts46_map(label, label_len, mapped,
                                   sizeof mapped / sizeof mapped[0]);
    if (required > sizeof mapped / sizeof mapped[0]) return XUIC_ERR_BUFFER_TOO_SMALL;
    out->mapped_length = required;
    out->valid = unicodoid_uts46_check_label(mapped, required);
    out->all_ascii = true;
    for (size_t i = 0; i < required; ++i) {
        if (mapped[i] >= 0x80) { out->all_ascii = false; break; }
    }
    (void)idna;
    return XUIC_OK;
}
