#ifndef XUIC_UDAT_H
#define XUIC_UDAT_H

/** @file xuic_udat.h  XUIC date/time formatting (ICU udat.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_udat xuic_udat_t;

/** Calendar fields to format.  Month and day are 1-based. */
typedef struct xuic_udat_datetime {
    int32_t year;
    int32_t month;
    int32_t day;
    int32_t hour;
    int32_t minute;
    int32_t second;
} xuic_udat_datetime_t;

/**
 * @brief Open a date formatter.
 *
 * @param locale  Locale for calendar data (may be NULL).
 * @param pattern Date pattern using y, M, d, H, m, s (repeated letters set
 *                the field width), with text in single quotes.  NULL uses
 *                "yyyy-MM-dd HH:mm:ss".
 */
xuic_udat_t* xuic_udat_open(const char* locale, const char* pattern, xuic_status_t* status);

/** Release a formatter. */
void xuic_udat_close(xuic_udat_t* formatter);

/** Pattern of the formatter. */
const char* xuic_udat_pattern(const xuic_udat_t* formatter);

/** Calendar name for the locale (e.g. "gregorian"). */
const char* xuic_udat_calendar(const xuic_udat_t* formatter);

/**
 * @brief Format a date/time.
 *
 * On XUIC_ERR_BUFFER_TOO_SMALL, @p out_len receives the required size
 * (including the terminator).
 */
xuic_status_t xuic_udat_format(
    const xuic_udat_t* formatter,
    const xuic_udat_datetime_t* datetime,
    char* out,
    size_t cap,
    size_t* out_len);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UDAT_H */
