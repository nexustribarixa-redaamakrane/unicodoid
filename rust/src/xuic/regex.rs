//! XUIC regular-expression service (ICU `uregex` counterpart).
//!
//! The engine supports UTS #18 property escapes (`\p{...}`, `\P{...}`) over a
//! system's character values; full pattern compilation is a planned extension.

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::system::{EncodingSystem, native_to_scalar};
use crate::types::CharValue;
use crate::uts::uts18;
use crate::xuic::XuicStatus;

/// Compiled property-escape pattern.
pub struct Regex {
    pattern: String,
}

impl Regex {
    /// Open a pattern; invalid escapes are rejected.
    pub fn new(pattern: &str) -> Result<Self, XuicStatus> {
        if !uts18::is_valid_escape(pattern) {
            return Err(XuicStatus::InvalidArgument);
        }
        Ok(Self {
            pattern: pattern.to_owned(),
        })
    }

    /// Pattern text.
    pub fn pattern(&self) -> &str {
        &self.pattern
    }

    /// Test one character value against the pattern.
    pub fn matches(
        &self,
        system: &dyn EncodingSystem,
        ch: CharValue,
    ) -> Result<bool, XuicStatus> {
        if !system.has_unicode_profile() {
            return Err(XuicStatus::Unsupported);
        }
        let scalar = native_to_scalar(system, ch).map_err(|_| XuicStatus::NotFound)?;
        let kind = uts18::property_match(&self.pattern, scalar);
        if kind == uts18::kind::INVALID {
            return Err(XuicStatus::InvalidArgument);
        }
        Ok(kind != uts18::kind::NONE)
    }
}
