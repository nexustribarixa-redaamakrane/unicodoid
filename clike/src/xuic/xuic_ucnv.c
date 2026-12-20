#include "xuic/xuic_ucnv.h"

#include "unicodoid/unicodoid_alloc.h"

struct xuic_ucnv {
    const unicodoid_system_t* from;
    const unicodoid_system_t* to;
    xuic_ucnv_options_t options;
};

static xuic_status_t map_status(unicodoid_status_t st) {
    switch (st) {
        case UNICODOID_OK: return XUIC_OK;
        case UNICODOID_ERR_BUFFER_TOO_SMALL: return XUIC_ERR_BUFFER_TOO_SMALL;
        case UNICODOID_ERR_UNSUPPORTED: return XUIC_ERR_UNSUPPORTED;
        case UNICODOID_ERR_UNMAPPABLE_CHAR: return XUIC_ERR_NOT_FOUND;
        case UNICODOID_ERR_ALLOCATION_FAILED: return XUIC_ERR_ALLOCATION;
        case UNICODOID_ERR_INVALID_PARAM: return XUIC_ERR_INVALID_ARG;
        case UNICODOID_ERR_INVALID_CODE_UNIT:
        case UNICODOID_ERR_INCOMPLETE_SEQUENCE: return XUIC_ERR_INVALID_ARG;
        default: return XUIC_ERR_INTERNAL;
    }
}

xuic_ucnv_options_t xuic_ucnv_options_default(void) {
    xuic_ucnv_options_t options;
    options.policy = UNICODOID_POLICY_STRICT;
    options.replacement = 0;
    return options;
}

xuic_ucnv_t* xuic_ucnv_open(
    const unicodoid_system_t* from,
    const unicodoid_system_t* to,
    const xuic_ucnv_options_t* options,
    xuic_status_t* status
) {
    xuic_ucnv_t* converter;
    if (!status) return NULL;
    *status = XUIC_OK;
    if (!from || !to) {
        *status = XUIC_ERR_INVALID_ARG;
        return NULL;
    }
    converter = (xuic_ucnv_t*)unicodoid_malloc(sizeof *converter);
    if (!converter) {
        *status = XUIC_ERR_ALLOCATION;
        return NULL;
    }
    converter->from = from;
    converter->to = to;
    converter->options = options ? *options : xuic_ucnv_options_default();
    return converter;
}

void xuic_ucnv_close(xuic_ucnv_t* converter) {
    unicodoid_free(converter);
}

xuic_status_t xuic_ucnv_convert(
    xuic_ucnv_t* converter,
    const void* in,
    size_t in_len,
    void* out,
    size_t out_cap,
    size_t* out_len
) {
    unicodoid_transcode_config_t config = unicodoid_transcode_config_default();
    unicodoid_status_t st;
    if (!converter || !out_len || (!in && in_len > 0)) return XUIC_ERR_INVALID_ARG;
    config.policy = converter->options.policy;
    config.custom_replacement = converter->options.replacement;
    st = unicodoid_transcode(converter->from, in, in_len, converter->to, out, out_cap,
                             out_len, &config);
    return map_status(st);
}

const unicodoid_system_t* xuic_ucnv_from(const xuic_ucnv_t* converter) {
    return converter ? converter->from : NULL;
}

const unicodoid_system_t* xuic_ucnv_to(const xuic_ucnv_t* converter) {
    return converter ? converter->to : NULL;
}
