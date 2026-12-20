#ifndef XUIC_UNUM_H
#define XUIC_UNUM_H

/** @file xuic_unum.h  XUIC number formatting (ICU unum.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_unum xuic_unum_t;

/** Open a number formatter for a region (NULL = root symbols). */
xuic_unum_t* xuic_unum_open(const char* region, xuic_status_t* status);

/** Release a formatter. */
void xuic_unum_close(xuic_unum_t* formatter);

/** Locale grouping separator (e.g. ","). */
const char* xuic_unum_group_separator(const xuic_unum_t* formatter);

/** Locale decimal separator (e.g. "."). */
const char* xuic_unum_decimal_separator(const xuic_unum_t* formatter);

/** Locale minus sign (e.g. "-"). */
const char* xuic_unum_minus_sign(const xuic_unum_t* formatter);

/**
 * @brief Format a signed 64-bit integer with grouping every three digits.
 *
 * On XUIC_ERR_BUFFER_TOO_SMALL, @p out_len receives the required size
 * (including the terminator).
 */
xuic_status_t xuic_unum_format_int64(
    const xuic_unum_t* formatter,
    int64_t value,
    char* out,
    size_t cap,
    size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UNUM_H */
