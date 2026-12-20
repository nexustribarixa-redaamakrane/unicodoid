#ifndef XUIC_UNORM2_H
#define XUIC_UNORM2_H

/**
 * @file xuic_unorm2.h
 * @brief XUIC normalization service (ICU unorm2.h counterpart).
 *
 * A normalizer is bound to one Unicodoid encoding system and one
 * normalization form.  It never calls the OS; the system's codec and Unicode
 * profile define the text model.
 */

#include "xuic/xuic_core.h"

#include "unicodoid/unicodoid_normalization.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Opaque normalizer instance. */
typedef struct xuic_unorm2 xuic_unorm2_t;

/** Options for opening the default normalizer service. */
typedef struct xuic_unorm2_options {
    unicodoid_norm_form_t form;
} xuic_unorm2_options_t;

/**
 * @brief Open a normalizer for @p system and @p form.
 *
 * Requires the system to expose a usable Unicode profile.
 */
xuic_unorm2_t* xuic_unorm2_open(
    const unicodoid_system_t* system,
    unicodoid_norm_form_t form,
    xuic_status_t* status);

/** Release a normalizer. */
void xuic_unorm2_close(xuic_unorm2_t* normalizer);

/**
 * @brief Normalize a byte buffer.
 *
 * On XUIC_ERR_BUFFER_TOO_SMALL, @p out_len receives the required size.
 */
xuic_status_t xuic_unorm2_normalize(
    const xuic_unorm2_t* normalizer,
    const void* in,
    size_t in_len,
    void* out,
    size_t out_cap,
    size_t* out_len);

/** True when the buffer is already in the normalizer's form. */
bool xuic_unorm2_is_normalized(
    const xuic_unorm2_t* normalizer,
    const void* in,
    size_t in_len);

/** Normalization form of the instance. */
unicodoid_norm_form_t xuic_unorm2_form(const xuic_unorm2_t* normalizer);

/** Encoding system of the instance. */
const unicodoid_system_t* xuic_unorm2_system(const xuic_unorm2_t* normalizer);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UNORM2_H */
