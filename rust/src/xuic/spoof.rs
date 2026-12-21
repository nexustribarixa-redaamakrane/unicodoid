//! XUIC spoof/confusable detection (ICU `uspoof` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::uts::uts39;

/// UTS #39 confusable checker (stateless).
#[derive(Debug, Clone, Copy, Default)]
pub struct Spoof;

impl Spoof {
    /// Open a spoof checker.
    pub fn new() -> Self {
        Self
    }

    /// Confusable skeleton of a scalar sequence.
    pub fn skeleton(&self, cps: &[u32]) -> Vec<u32> {
        uts39::skeleton(cps)
    }

    /// Write the skeleton into `out`; returns the required length.
    pub fn skeleton_into(&self, cps: &[u32], out: &mut [u32]) -> usize {
        let skeleton = uts39::skeleton(cps);
        let written = skeleton.len().min(out.len());
        out[..written].copy_from_slice(&skeleton[..written]);
        skeleton.len()
    }

    /// True when two scalar sequences share a skeleton.
    pub fn are_confusable(&self, a: &[u32], b: &[u32]) -> bool {
        uts39::are_confusable(a, b)
    }
}
