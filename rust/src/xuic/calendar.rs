//! XUIC calendar service (ICU `ucal` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::uts::cldr;

/// Calendar data for a locale.
pub struct Calendar {
    locale: String,
}

impl Calendar {
    /// Open the calendar data for a locale (`None`/empty uses the root data).
    pub fn new(locale: Option<&str>) -> Self {
        Self {
            locale: locale.unwrap_or("").to_owned(),
        }
    }

    /// Locale of this instance (empty when none was given).
    pub fn locale(&self) -> &str {
        &self.locale
    }

    fn effective_locale(&self) -> &str {
        if self.locale.is_empty() {
            "en"
        } else {
            &self.locale
        }
    }

    /// Calendar name (e.g. `"gregory"`).
    pub fn calendar(&self) -> &'static str {
        cldr::calendar(self.effective_locale())
    }

    /// First day of the week (0 = Sunday .. 6 = Saturday).
    pub fn first_day_of_week(&self) -> i32 {
        cldr::first_weekday(self.effective_locale())
    }

    /// Number of months in a year.
    pub fn month_count(&self) -> usize {
        cldr::month_count()
    }

    /// Number of days in a month (1-based month, leap-year flag).
    pub fn days_in_month(&self, month: i32, leap: bool) -> usize {
        cldr::day_count(month, leap)
    }
}
