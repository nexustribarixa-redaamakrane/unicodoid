#include "xuic/xuic_ucal.h"

#include "unicodoid/unicodoid_alloc.h"
#include "unicodoid/uts/uts35_cldr/cldr_dates.h"
#include "unicodoid/uts/uts35_cldr/cldr_general.h"

#include <string.h>

struct xuic_ucal {
    char locale[32];
};

xuic_ucal_t* xuic_ucal_open(const char* locale, xuic_status_t* status) {
    xuic_ucal_t* calendar = (xuic_ucal_t*)unicodoid_malloc(sizeof *calendar);
    if (!calendar) { if (status) *status = XUIC_ERR_ALLOCATION; return NULL; }
    calendar->locale[0] = '\0';
    if (locale) {
        size_t len = strlen(locale);
        if (len >= sizeof calendar->locale) len = sizeof calendar->locale - 1;
        memcpy(calendar->locale, locale, len);
        calendar->locale[len] = '\0';
    }
    if (status) *status = XUIC_OK;
    return calendar;
}

void xuic_ucal_close(xuic_ucal_t* calendar) {
    unicodoid_free(calendar);
}

const char* xuic_ucal_calendar(const xuic_ucal_t* calendar) {
    return unicodoid_cldr_calendar(calendar && calendar->locale[0] ? calendar->locale : "en");
}

int xuic_ucal_first_day_of_week(const xuic_ucal_t* calendar) {
    return unicodoid_cldr_first_weekday(
        calendar && calendar->locale[0] ? calendar->locale : "en");
}

size_t xuic_ucal_month_count(const xuic_ucal_t* calendar) {
    return unicodoid_cldr_month_count(
        calendar && calendar->locale[0] ? calendar->locale : "en");
}

size_t xuic_ucal_days_in_month(const xuic_ucal_t* calendar, int month, bool leap) {
    return unicodoid_cldr_day_count(
        calendar && calendar->locale[0] ? calendar->locale : "en", month, leap);
}
