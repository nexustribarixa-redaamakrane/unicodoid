//! XUIC message formatting (ICU `umsg` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::xuic::XuicStatus;

/// Message formatter with numeric arguments `{0}`, `{1}`, ... and single-quote
/// literals (`''` is a literal quote).
pub struct MessageFormatter {
    pattern: String,
    locale: String,
}

impl MessageFormatter {
    /// Create a formatter for a locale (may be empty) and pattern.
    pub fn new(locale: Option<&str>, pattern: &str) -> Self {
        Self {
            pattern: pattern.to_owned(),
            locale: locale.unwrap_or("").to_owned(),
        }
    }

    /// Pattern of this formatter.
    pub fn pattern(&self) -> &str {
        &self.pattern
    }

    /// Locale of this formatter (empty when none was given).
    pub fn locale(&self) -> &str {
        &self.locale
    }

    /// Format the pattern with integer arguments.
    pub fn format(&self, args: &[i64]) -> Result<String, XuicStatus> {
        let chars: Vec<char> = self.pattern.chars().collect();
        let mut out = String::new();
        let mut quoted = false;
        let mut i = 0;

        while i < chars.len() {
            let c = chars[i];
            if c == '\'' {
                if chars.get(i + 1) == Some(&'\'') {
                    out.push('\'');
                    i += 2;
                    continue;
                }
                quoted = !quoted;
                i += 1;
                continue;
            }

            if !quoted && c == '{' {
                let mut index: usize = 0;
                let mut any = false;
                let mut j = i + 1;
                while j < chars.len() && chars[j].is_ascii_digit() {
                    index = index * 10 + chars[j].to_digit(10).unwrap_or(0) as usize;
                    any = true;
                    j += 1;
                }
                if any && chars.get(j) == Some(&'}') {
                    let arg = args.get(index).ok_or(XuicStatus::InvalidArgument)?;
                    out.push_str(&arg.to_string());
                    i = j + 1;
                    continue;
                }
            }

            out.push(c);
            i += 1;
        }
        Ok(out)
    }

    /// Format into a caller-provided buffer; returns the bytes written.
    pub fn format_into(
        &self,
        args: &[i64],
        destination: &mut [u8],
    ) -> Result<usize, XuicStatus> {
        let text = self.format(args)?;
        let bytes = text.as_bytes();
        if bytes.len() > destination.len() {
            return Err(XuicStatus::BufferTooSmall);
        }
        destination[..bytes.len()].copy_from_slice(bytes);
        Ok(bytes.len())
    }
}
