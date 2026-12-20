#ifndef XUIC_UCHAR_H
#define XUIC_UCHAR_H

/**
 * @file xuic_uchar.h
 * @brief XUIC character property service (ICU uchar.h counterpart).
 *
 * Values are native character values of a Unicodoid system.  They are
 * mapped through the system's Unicode profile; a value outside the profile
 * yields XUIC_ERR_NOT_FOUND.  (ICU-X in UCS-X supplies the extended-space
 * defaults for code points above U+10FFFF.)
 */

#include "xuic/xuic_core.h"

#include "unicodoid/unicodoid_properties.h"

#ifdef __cplusplus
extern "C" {
#endif

/** General category of a value (unicodoid_category_t). */
int32_t xuic_uchar_general_category(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status);

/** True when the value is alphabetic. */
bool xuic_uchar_is_alphabetic(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status);

/** True when the value is whitespace. */
bool xuic_uchar_is_whitespace(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status);

/** Uppercase mapping of a value (the value itself when unchanged). */
unicodoid_char64_t xuic_uchar_toupper(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status);

/** Lowercase mapping of a value (the value itself when unchanged). */
unicodoid_char64_t xuic_uchar_tolower(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status);

/** Canonical combining class of a value. */
int32_t xuic_uchar_combining_class(
    const unicodoid_system_t* system,
    unicodoid_char64_t ch,
    xuic_status_t* status);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UCHAR_H */
