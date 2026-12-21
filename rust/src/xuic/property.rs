//! XUIC character property service (ICU `uchar` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::properties::{self, Category};
use crate::system::{EncodingSystem, native_to_scalar};
use crate::types::CharValue;
use crate::xuic::XuicStatus;

/// Character property service bound to one encoding system.
///
/// Every query maps the native value through the system's Unicode profile and
/// reports [`XuicStatus::Unsupported`] for systems without one.
pub struct CharacterProperties<'a> {
    system: &'a dyn EncodingSystem,
}

impl<'a> CharacterProperties<'a> {
    pub fn new(system: &'a dyn EncodingSystem) -> Self {
        Self { system }
    }

    pub fn system(&self) -> &'a dyn EncodingSystem {
        self.system
    }

    /// General category group of a value.
    pub fn general_category(&self, ch: CharValue) -> Result<Category, XuicStatus> {
        properties::system_general_category(self.system, ch).map_err(XuicStatus::from)
    }

    /// True when the value is alphabetic.
    pub fn is_alphabetic(&self, ch: CharValue) -> Result<bool, XuicStatus> {
        properties::system_is_alphabetic(self.system, ch).map_err(XuicStatus::from)
    }

    /// True when the value is whitespace.
    pub fn is_whitespace(&self, ch: CharValue) -> Result<bool, XuicStatus> {
        properties::system_is_whitespace(self.system, ch).map_err(XuicStatus::from)
    }

    /// Uppercase mapping of a value.
    pub fn to_uppercase(&self, ch: CharValue) -> Result<CharValue, XuicStatus> {
        properties::system_to_uppercase(self.system, ch).map_err(XuicStatus::from)
    }

    /// Lowercase mapping of a value.
    pub fn to_lowercase(&self, ch: CharValue) -> Result<CharValue, XuicStatus> {
        properties::system_to_lowercase(self.system, ch).map_err(XuicStatus::from)
    }

    /// Canonical combining class of a value.
    pub fn combining_class(&self, ch: CharValue) -> Result<u8, XuicStatus> {
        let scalar = native_to_scalar(self.system, ch).map_err(XuicStatus::from)?;
        Ok(properties::combining_class(scalar))
    }
}
