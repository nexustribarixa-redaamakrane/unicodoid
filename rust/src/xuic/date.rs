//! XUIC date/time pattern formatting (ICU `udat` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::uts::cldr;
use crate::xuic::XuicStatus;

/// Default pattern used when none is supplied.
pub const DEFAULT_DATE_PATTERN: &str = "yyyy-MM-dd HH:mm:ss";

/// Calendar fields to format.  Month and day are 1-based.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct DateTime {
    pub year: i32,
    pub month: i32,
    pub day: i32,
    pub hour: i32,
    pub minute: i32,
    pub second: i32,
}

/// Pattern-driven date formatter.
///
/// The pattern uses `y`, `M`, `d`, `H`, `m`, `s` (repeated letters set the
/// field width); text in single quotes is literal.
pub struct DateFormatter {
    pattern: String,
    calendar: &'static str,
}

impl DateFormatter {
    /// Open a formatter for a locale (used for calendar data) and pattern.
    pub fn new(locale: Option<&str>, pattern: Option<&str>) -> Self {
        Self {
            pattern: pattern.unwrap_or(DEFAULT_DATE_PATTERN).to_owned(),
            calendar: cldr::calendar(locale.unwrap_or("en")),
        }
    }

    /// Pattern of this formatter.
    pub fn pattern(&self) -> &str {
        &self.pattern
    }

    /// Calendar name for the locale (e.g. `"gregory"`).
    pub fn calendar(&self) -> &'static str {
        self.calendar
    }

    /// Format a date/time into a new string.
    pub fn format(&self, datetime: &DateTime) -> String {
        let mut out = String::new();
        let mut quoted = false;
        let mut chars = self.pattern.chars().peekable();

        while let Some(c) = chars.next() {
            if c == '\'' {
                quoted = !quoted;
                continue;
            }
            if !quoted && matches!(c, 'y' | 'M' | 'd' | 'H' | 'm' | 's') {
                let mut width = 1;
                while chars.peek() == Some(&c) {
                    chars.next();
                    width += 1;
                }
                put_number(&mut out, field_value(datetime, c), width);
                continue;
            }
            out.push(c);
        }
        out
    }

    /// Format into a caller-provided buffer; returns the bytes written.
    pub fn format_into(
        &self,
        datetime: &DateTime,
        destination: &mut [u8],
    ) -> Result<usize, XuicStatus> {
        let text = self.format(datetime);
        let bytes = text.as_bytes();
        if bytes.len() > destination.len() {
            return Err(XuicStatus::BufferTooSmall);
        }
        destination[..bytes.len()].copy_from_slice(bytes);
        Ok(bytes.len())
    }
}

fn field_value(datetime: &DateTime, field: char) -> i32 {
    match field {
        'y' => datetime.year,
        'M' => datetime.month,
        'd' => datetime.day,
        'H' => datetime.hour,
        'm' => datetime.minute,
        's' => datetime.second,
        _ => 0,
    }
}

fn put_number(out: &mut String, value: i32, width: usize) {
    let magnitude = if value < 0 { 0 } else { value as u32 };
    let mut text = magnitude.to_string();
    while text.len() < width {
        text.insert(0, '0');
    }
    out.push_str(&text);
}
