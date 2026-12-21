//! XUIC collation service (ICU `ucol` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::system::EncodingSystem;
use crate::text_string::TextString;
use crate::uts::uts10::{self, CollationOptions};
use crate::xuic::XuicStatus;

/// Collator bound to one encoding system.
///
/// Requires a system with a Unicode profile; the comparison and sort-key work
/// is done by [`crate::uts::uts10`].
pub struct Collator<'a> {
    system: &'a dyn EncodingSystem,
    options: CollationOptions,
}

impl<'a> Collator<'a> {
    /// Collator with the default (tertiary) options.
    pub fn new(system: &'a dyn EncodingSystem) -> Result<Self, XuicStatus> {
        Self::with_options(system, CollationOptions::default())
    }

    /// Collator with explicit options.
    pub fn with_options(
        system: &'a dyn EncodingSystem,
        options: CollationOptions,
    ) -> Result<Self, XuicStatus> {
        if !system.has_unicode_profile() {
            return Err(XuicStatus::Unsupported);
        }
        Ok(Self { system, options })
    }

    /// Collation options of this instance.
    pub fn options(&self) -> &CollationOptions {
        &self.options
    }

    /// Compare two encoded buffers: negative, zero, or positive.
    pub fn compare(&self, a: &[u8], b: &[u8]) -> Result<i32, XuicStatus> {
        let a = TextString::from_bytes(self.system, a).map_err(XuicStatus::from)?;
        let b = TextString::from_bytes(self.system, b).map_err(XuicStatus::from)?;
        uts10::try_collate(&a, &b, &self.options).map_err(XuicStatus::from)
    }

    /// Binary sort key.
    pub fn sort_key(&self, input: &[u8]) -> Result<Vec<u8>, XuicStatus> {
        let text = TextString::from_bytes(self.system, input).map_err(XuicStatus::from)?;
        uts10::sort_key(&text, &self.options).map_err(XuicStatus::from)
    }

    /// Binary sort key into a caller-provided buffer.
    pub fn sort_key_into(
        &self,
        input: &[u8],
        destination: &mut [u8],
    ) -> Result<usize, XuicStatus> {
        let text = TextString::from_bytes(self.system, input).map_err(XuicStatus::from)?;
        uts10::sort_key_into(&text, &self.options, destination).map_err(XuicStatus::from)
    }
}
