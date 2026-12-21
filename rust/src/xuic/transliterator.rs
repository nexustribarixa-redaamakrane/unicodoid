//! XUIC transliteration (ICU `utrans` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::xuic::XuicStatus;

/// Rule-based transliterator.
///
/// `Any-Null` is the identity transliterator; other ids are application
/// defined: open a named instance and add rules to it.
pub struct Transliterator {
    id: String,
    rules: Vec<(u32, Vec<u32>)>,
}

impl Transliterator {
    /// Open a transliterator by id.
    pub fn new(id: &str) -> Self {
        Self {
            id: id.to_owned(),
            rules: Vec::new(),
        }
    }

    /// Identifier of this transliterator.
    pub fn id(&self) -> &str {
        &self.id
    }

    /// Add (or replace) a rule: one source scalar becomes a sequence.
    pub fn add_rule(&mut self, from: u32, to: &[u32]) {
        match self.rules.iter_mut().find(|(source, _)| *source == from) {
            Some(rule) => rule.1 = to.to_vec(),
            None => self.rules.push((from, to.to_vec())),
        }
    }

    /// Number of rules (excluding identity behaviour).
    pub fn rule_count(&self) -> usize {
        self.rules.len()
    }

    /// Transliterate into a newly allocated vector.
    pub fn transliterate(&self, input: &[u32]) -> Vec<u32> {
        let mut out = Vec::new();
        for &cp in input {
            match self.rules.iter().find(|(source, _)| *source == cp) {
                Some((_, target)) => out.extend_from_slice(target),
                None => out.push(cp),
            }
        }
        out
    }

    /// Transliterate into a caller-provided buffer; returns the length.
    pub fn transliterate_into(
        &self,
        input: &[u32],
        destination: &mut [u32],
    ) -> Result<usize, XuicStatus> {
        let out = self.transliterate(input);
        if out.len() > destination.len() {
            return Err(XuicStatus::BufferTooSmall);
        }
        destination[..out.len()].copy_from_slice(&out);
        Ok(out.len())
    }
}
