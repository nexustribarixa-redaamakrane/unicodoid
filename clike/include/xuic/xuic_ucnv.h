#ifndef XUIC_UCNV_H
#define XUIC_UCNV_H

/**
 * @file xuic_ucnv.h
 * @brief XUIC converter service (ICU ucnv.h counterpart).
 *
 * Converts text between two Unicodoid encoding systems, one direction per
 * instance.  Values are bridged through Unicode profiles or an explicit
 * bridge supplied by the systems themselves.
 */

#include "xuic/xuic_core.h"

#include "unicodoid/unicodoid_transcode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Opaque converter instance. */
typedef struct xuic_ucnv xuic_ucnv_t;

/** Conversion options. */
typedef struct xuic_ucnv_options {
    unicodoid_transcode_policy_t policy;
    unicodoid_char64_t replacement; /**< 0 = destination default */
} xuic_ucnv_options_t;

/** Default options: strict policy. */
xuic_ucnv_options_t xuic_ucnv_options_default(void);

/** Open a converter from @p from to @p to. */
xuic_ucnv_t* xuic_ucnv_open(
    const unicodoid_system_t* from,
    const unicodoid_system_t* to,
    const xuic_ucnv_options_t* options,
    xuic_status_t* status);

/** Release a converter. */
void xuic_ucnv_close(xuic_ucnv_t* converter);

/**
 * @brief Convert a buffer.
 *
 * On XUIC_ERR_BUFFER_TOO_SMALL, @p out_len receives the required size.
 * Unmappable input yields XUIC_ERR_NOT_FOUND under the strict policy.
 */
xuic_status_t xuic_ucnv_convert(
    xuic_ucnv_t* converter,
    const void* in,
    size_t in_len,
    void* out,
    size_t out_cap,
    size_t* out_len);

/** Source system. */
const unicodoid_system_t* xuic_ucnv_from(const xuic_ucnv_t* converter);

/** Destination system. */
const unicodoid_system_t* xuic_ucnv_to(const xuic_ucnv_t* converter);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UCNV_H */
