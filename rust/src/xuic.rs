//! XUIC port: ICU-shaped services over Unicodoid encoding systems.
//!
//! Mirrors the C XUIC surface.  This first Rust slice contains the core
//! types and the normalization service (the ICU `unorm2` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::normalization::{self, NormalizationForm};
use crate::system::EncodingSystem;
use crate::types::Status;

/// XUIC version string.
pub const XUIC_VERSION: &str = "0.1.0";

/// Status codes of the XUIC services (ICU `UErrorCode` shape).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum XuicStatus {
    Ok = 0,
    InvalidArgument = -1,
    BufferTooSmall = -2,
    Unsupported = -3,
    NotFound = -4,
    Allocation = -5,
    Internal = -6,
}

impl XuicStatus {
    /// Stable human-readable name.
    pub fn name(self) -> &'static str {
        match self {
            XuicStatus::Ok => "ok",
            XuicStatus::InvalidArgument => "invalid argument",
            XuicStatus::BufferTooSmall => "buffer too small",
            XuicStatus::Unsupported => "unsupported",
            XuicStatus::NotFound => "not found",
            XuicStatus::Allocation => "allocation failed",
            XuicStatus::Internal => "internal error",
        }
    }
}

impl From<Status> for XuicStatus {
    fn from(status: Status) -> Self {
        match status {
            Status::Ok => XuicStatus::Ok,
            Status::BufferTooSmall => XuicStatus::BufferTooSmall,
            Status::Unsupported => XuicStatus::Unsupported,
            Status::InvalidParam => XuicStatus::InvalidArgument,
            Status::NotFound => XuicStatus::NotFound,
            Status::AllocationFailed => XuicStatus::Allocation,
            _ => XuicStatus::Internal,
        }
    }
}

/// Service families, mirroring ICU's module families.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum XuicServiceKind {
    Property,
    Normalizer,
    Converter,
    Collator,
    BreakIterator,
    Set,
}

impl XuicServiceKind {
    /// Stable name.
    pub fn name(self) -> &'static str {
        match self {
            XuicServiceKind::Property => "property",
            XuicServiceKind::Normalizer => "normalizer",
            XuicServiceKind::Converter => "converter",
            XuicServiceKind::Collator => "collator",
            XuicServiceKind::BreakIterator => "break_iterator",
            XuicServiceKind::Set => "set",
        }
    }
}

/// Normalization service bound to an encoding system (ICU `unorm2` analog).
#[derive(Clone)]
pub struct Normalizer<'a> {
    system: &'a dyn EncodingSystem,
    form: NormalizationForm,
}

impl<'a> Normalizer<'a> {
    /// Create a normalizer; a custom form is not supported.
    pub fn new(
        system: &'a dyn EncodingSystem,
        form: NormalizationForm,
    ) -> Result<Self, XuicStatus> {
        if form == NormalizationForm::Custom {
            return Err(XuicStatus::Unsupported);
        }
        Ok(Self { system, form })
    }

    /// Normalization form of this instance.
    pub fn form(&self) -> NormalizationForm {
        self.form
    }

    /// Encoding system of this instance.
    pub fn system(&self) -> &'a dyn EncodingSystem {
        self.system
    }

    /// Normalize into a newly allocated vector.
    pub fn normalize(&self, input: &[u8]) -> Result<Vec<u8>, XuicStatus> {
        normalization::normalize(self.system, input, self.form).map_err(XuicStatus::from)
    }

    /// Normalize into a caller-provided buffer; returns the bytes written.
    pub fn normalize_into(
        &self,
        input: &[u8],
        destination: &mut [u8],
    ) -> Result<usize, XuicStatus> {
        normalization::normalize_into(self.system, input, self.form, destination)
            .map_err(XuicStatus::from)
    }

    /// True when the buffer is already in this form.
    pub fn is_normalized(&self, input: &[u8]) -> bool {
        normalization::is_normalized(self.system, input, self.form)
    }
}
