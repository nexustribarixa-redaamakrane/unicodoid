//! XUIC IDNA processing (ICU `uidna` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::uts::uts46;
use crate::xuic::XuicStatus;

/// Result of analysing one label.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct LabelInfo {
    /// Scalars after mapping + normalization.
    pub mapped_length: usize,
    /// Label passes UTS #46 validation.
    pub valid: bool,
    /// Mapped label is ASCII-only.
    pub all_ascii: bool,
}

/// UTS #46 IDNA processor (stateless).
#[derive(Debug, Clone, Copy, Default)]
pub struct Idna;

impl Idna {
    /// Open an IDNA processor.
    pub fn new() -> Self {
        Self
    }

    /// UTS #46 disposition of one scalar (`DISALLOWED` beyond U+10FFFF).
    pub fn disposition(&self, cp: u32) -> i32 {
        if cp > 0x10FFFF || (0xD800..=0xDFFF).contains(&cp) {
            return uts46::disp::DISALLOWED as i32;
        }
        uts46::disposition(cp) as i32
    }

    /// Map and normalize a label (UTS #46 steps 4-6).
    pub fn map_label(&self, input: &[u32]) -> Vec<u32> {
        uts46::map(input)
    }

    /// Map and normalize into a caller-provided buffer; returns the length.
    pub fn map_label_into(
        &self,
        input: &[u32],
        destination: &mut [u32],
    ) -> Result<usize, XuicStatus> {
        let mapped = uts46::map(input);
        if mapped.len() > destination.len() {
            return Err(XuicStatus::BufferTooSmall);
        }
        destination[..mapped.len()].copy_from_slice(&mapped);
        Ok(mapped.len())
    }

    /// Analyse a label: mapped length, validity and ASCII-ness.
    pub fn label_info(&self, label: &[u32]) -> LabelInfo {
        let mapped = uts46::map(label);
        LabelInfo {
            mapped_length: mapped.len(),
            valid: uts46::check_label(&mapped),
            all_ascii: mapped.iter().all(|&cp| cp < 0x80),
        }
    }
}
