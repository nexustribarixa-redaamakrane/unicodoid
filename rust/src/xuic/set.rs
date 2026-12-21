//! XUIC 64-bit range set algebra (ICU `uset` counterpart).
//!
//! A set is an ordered list of disjoint, non-adjacent closed 64-bit ranges, so
//! it covers the whole Unicodoid value space rather than only Unicode scalars.

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::xuic::XuicStatus;

/// Ordered set of closed `u64` ranges.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Set {
    ranges: Vec<(u64, u64)>,
}

impl Set {
    /// Create an empty set.
    pub fn new() -> Self {
        Self::default()
    }

    /// True when the set holds no values.
    pub fn is_empty(&self) -> bool {
        self.ranges.is_empty()
    }

    /// Add one value.
    pub fn add(&mut self, value: u64) {
        self.insert_range(value, value);
    }

    /// Add a closed range `[start, end]`.
    pub fn add_range(&mut self, start: u64, end: u64) -> Result<(), XuicStatus> {
        if start > end {
            return Err(XuicStatus::InvalidArgument);
        }
        self.insert_range(start, end);
        Ok(())
    }

    /// Remove one value.
    pub fn remove(&mut self, value: u64) {
        let _ = self.remove_range(value, value);
    }

    /// Remove a closed range `[start, end]`.
    pub fn remove_range(&mut self, start: u64, end: u64) -> Result<(), XuicStatus> {
        if start > end {
            return Err(XuicStatus::InvalidArgument);
        }

        let mut i = 0;
        while i < self.ranges.len() {
            let (range_start, range_end) = self.ranges[i];
            if range_end < start || range_start > end {
                i += 1;
                continue;
            }
            if range_start < start && range_end > end {
                self.ranges.insert(i + 1, (end + 1, range_end));
                self.ranges[i].1 = start - 1;
                return Ok(());
            }
            if range_start < start {
                self.ranges[i].1 = start - 1;
                i += 1;
                continue;
            }
            if range_end > end {
                self.ranges[i].0 = end + 1;
                return Ok(());
            }
            self.ranges.remove(i);
        }
        Ok(())
    }

    /// Membership test (binary search over the ranges).
    pub fn contains(&self, value: u64) -> bool {
        let mut low = 0;
        let mut high = self.ranges.len();
        while low < high {
            let mid = low + (high - low) / 2;
            let (start, end) = self.ranges[mid];
            if value < start {
                high = mid;
            } else if value > end {
                low = mid + 1;
            } else {
                return true;
            }
        }
        false
    }

    /// Number of values in the set, or 0 when the count overflows `u64`.
    pub fn size(&self) -> u64 {
        let mut total: u64 = 0;
        for &(start, end) in &self.ranges {
            let span = end - start;
            if span == u64::MAX || total > u64::MAX - span - 1 {
                return 0;
            }
            total += span + 1;
        }
        total
    }

    /// Number of stored ranges.
    pub fn range_count(&self) -> usize {
        self.ranges.len()
    }

    /// Range at `index`, or `None` when out of bounds.
    pub fn range_at(&self, index: usize) -> Option<(u64, u64)> {
        self.ranges.get(index).copied()
    }

    /// Iterate over the stored ranges in ascending order.
    pub fn ranges(&self) -> impl Iterator<Item = (u64, u64)> + '_ {
        self.ranges.iter().copied()
    }

    /// Replace the set with its complement within `[start, end]`.
    pub fn complement(&mut self, start: u64, end: u64) -> Result<(), XuicStatus> {
        if start > end {
            return Err(XuicStatus::InvalidArgument);
        }

        let mut inside = Set::new();
        inside.add_range(start, end)?;
        self.intersect(&inside);

        let old = core::mem::take(&mut self.ranges);
        let mut cursor = start;
        for &(range_start, range_end) in &old {
            if range_start > cursor {
                self.add_range(cursor, range_start - 1)?;
            }
            if range_end >= cursor {
                cursor = range_end.saturating_add(1);
            }
            if cursor > end {
                break;
            }
        }
        if cursor <= end {
            self.add_range(cursor, end)?;
        }
        Ok(())
    }

    /// Intersect with another set.
    pub fn intersect(&mut self, other: &Set) {
        let mut result = Set::new();
        let mut a = 0;
        let mut b = 0;
        while a < self.ranges.len() && b < other.ranges.len() {
            let start = self.ranges[a].0.max(other.ranges[b].0);
            let end = self.ranges[a].1.min(other.ranges[b].1);
            if start <= end {
                result.insert_range(start, end);
            }
            if self.ranges[a].1 < other.ranges[b].1 {
                a += 1;
            } else {
                b += 1;
            }
        }
        self.ranges = result.ranges;
    }

    fn insert_range(&mut self, mut start: u64, mut end: u64) {
        let lo = start.saturating_sub(1);
        let hi = end.saturating_add(1);

        let mut i = 0;
        while i < self.ranges.len() && self.ranges[i].1 < lo {
            i += 1;
        }
        let first = i;
        while i < self.ranges.len() && self.ranges[i].0 <= hi {
            if self.ranges[i].0 < start {
                start = self.ranges[i].0;
            }
            if self.ranges[i].1 > end {
                end = self.ranges[i].1;
            }
            i += 1;
        }

        let merged = i - first;
        if merged == 0 {
            self.ranges.insert(first, (start, end));
        } else {
            self.ranges[first] = (start, end);
            if merged > 1 {
                self.ranges.drain(first + 1..first + merged);
            }
        }
    }
}
