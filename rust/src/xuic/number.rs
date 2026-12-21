//! XUIC number formatting (ICU `unum` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::uts::cldr::{self, NumberSymbols};
use crate::xuic::XuicStatus;

/// Locale-aware integer formatting with grouping.
pub struct NumberFormatter {
    symbols: NumberSymbols,
}

impl NumberFormatter {
    /// Open a formatter for a region (`None` uses the root symbols).
    pub fn new(region: Option<&str>) -> Self {
        Self {
            symbols: cldr::number_symbols(region),
        }
    }

    /// Locale grouping separator.
    pub fn group_separator(&self) -> &'static str {
        self.symbols.group
    }

    /// Locale decimal separator.
    pub fn decimal_separator(&self) -> &'static str {
        self.symbols.decimal
    }

    /// Locale minus sign.
    pub fn minus_sign(&self) -> &'static str {
        self.symbols.minus
    }

    /// Format a signed 64-bit integer with grouping every three digits.
    pub fn format_int64(&self, value: i64) -> String {
        let mut out = String::new();
        if value < 0 {
            out.push_str(self.symbols.minus);
        }

        let mut magnitude = value.unsigned_abs();
        let mut digits = [0u8; 20];
        let mut n = 0;
        loop {
            digits[n] = b'0' + (magnitude % 10) as u8;
            n += 1;
            magnitude /= 10;
            if magnitude == 0 {
                break;
            }
        }

        for i in (0..n).rev() {
            out.push(digits[i] as char);
            if i > 0 && i % 3 == 0 {
                out.push_str(self.symbols.group);
            }
        }
        out
    }

    /// Format into a caller-provided buffer; returns the bytes written.
    pub fn format_int64_into(
        &self,
        value: i64,
        destination: &mut [u8],
    ) -> Result<usize, XuicStatus> {
        let text = self.format_int64(value);
        let bytes = text.as_bytes();
        if bytes.len() > destination.len() {
            return Err(XuicStatus::BufferTooSmall);
        }
        destination[..bytes.len()].copy_from_slice(bytes);
        Ok(bytes.len())
    }
}
