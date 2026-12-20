#ifndef XUIC_UMSG_H
#define XUIC_UMSG_H

/** @file xuic_umsg.h  XUIC message formatting (ICU umsg.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_umsg xuic_umsg_t;

/**
 * @brief Open a message formatter.
 *
 * The pattern supports numeric arguments `{0}`, `{1}`, ... and quoted
 * literals with single quotes (`''` is a literal quote).  Plural/select
 * arguments are a planned extension.
 */
xuic_umsg_t* xuic_umsg_open(const char* locale, const char* pattern, xuic_status_t* status);

/** Release a formatter. */
void xuic_umsg_close(xuic_umsg_t* formatter);

/** Pattern of the formatter. */
const char* xuic_umsg_pattern(const xuic_umsg_t* formatter);

/** Locale of the formatter ("" when none was given). */
const char* xuic_umsg_locale(const xuic_umsg_t* formatter);

/**
 * @brief Format the pattern with integer arguments.
 *
 * On XUIC_ERR_BUFFER_TOO_SMALL, @p out_len receives the required size
 * (including the terminator).  A reference to a missing argument yields
 * XUIC_ERR_INVALID_ARG.
 */
xuic_status_t xuic_umsg_format(
    const xuic_umsg_t* formatter,
    const int64_t* args,
    size_t arg_count,
    char* out,
    size_t cap,
    size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UMSG_H */
