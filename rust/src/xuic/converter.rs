//! XUIC converter service (ICU `ucnv` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::system::EncodingSystem;
use crate::transcode::{self, TranscodeConfig};
use crate::types::{CharValue, TranscodePolicy};
use crate::xuic::XuicStatus;

/// One-directional converter between two encoding systems.
///
/// The conversion itself is [`crate::transcode`]: same-system copies,
/// Unicode-profile pairs route through scalar values, and unrelated systems
/// need an explicit bridge (which the XUIC options do not expose).
pub struct Converter<'a> {
    from: &'a dyn EncodingSystem,
    to: &'a dyn EncodingSystem,
    policy: TranscodePolicy,
    replacement: Option<CharValue>,
}

impl<'a> Converter<'a> {
    /// Strict converter with the destination's default replacement.
    pub fn new(from: &'a dyn EncodingSystem, to: &'a dyn EncodingSystem) -> Self {
        Self {
            from,
            to,
            policy: TranscodePolicy::Strict,
            replacement: None,
        }
    }

    /// Converter with an explicit policy and optional replacement value.
    pub fn with_options(
        from: &'a dyn EncodingSystem,
        to: &'a dyn EncodingSystem,
        policy: TranscodePolicy,
        replacement: Option<CharValue>,
    ) -> Self {
        Self {
            from,
            to,
            policy,
            replacement,
        }
    }

    fn config(&self) -> TranscodeConfig<'static> {
        let mut config = TranscodeConfig::default();
        config.policy = self.policy;
        config.custom_replacement = self.replacement;
        config
    }

    /// Convert into a newly allocated byte vector.
    pub fn convert(&self, input: &[u8]) -> Result<Vec<u8>, XuicStatus> {
        transcode::transcode(self.from, input, self.to, &self.config())
            .map_err(XuicStatus::from)
    }

    /// Convert into a caller-provided buffer; returns the bytes written.
    ///
    /// [`XuicStatus::BufferTooSmall`] means the destination was too small;
    /// call [`Converter::convert`] to learn the required size.
    pub fn convert_into(
        &self,
        input: &[u8],
        destination: &mut [u8],
    ) -> Result<usize, XuicStatus> {
        let out = self.convert(input)?;
        if out.len() > destination.len() {
            return Err(XuicStatus::BufferTooSmall);
        }
        destination[..out.len()].copy_from_slice(&out);
        Ok(out.len())
    }

    /// Source system.
    pub fn from(&self) -> &'a dyn EncodingSystem {
        self.from
    }

    /// Destination system.
    pub fn to(&self) -> &'a dyn EncodingSystem {
        self.to
    }
}
