#ifndef XUIC_UCAL_H
#define XUIC_UCAL_H

/** @file xuic_ucal.h  XUIC calendar service (ICU ucal.h counterpart). */

#include "xuic/xuic_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xuic_ucal xuic_ucal_t;

/** Open the calendar data for a locale (NULL/"" uses the root locale). */
xuic_ucal_t* xuic_ucal_open(const char* locale, xuic_status_t* status);

/** Release a calendar. */
void xuic_ucal_close(xuic_ucal_t* calendar);

/** Calendar name (e.g. "gregorian"). */
const char* xuic_ucal_calendar(const xuic_ucal_t* calendar);

/** First day of the week (0 = Sunday .. 6 = Saturday). */
int xuic_ucal_first_day_of_week(const xuic_ucal_t* calendar);

/** Number of months in a year. */
size_t xuic_ucal_month_count(const xuic_ucal_t* calendar);

/** Number of days in a month (1-based month, leap-year flag). */
size_t xuic_ucal_days_in_month(const xuic_ucal_t* calendar, int month, bool leap);

#ifdef __cplusplus
}
#endif

#endif /* XUIC_UCAL_H */
