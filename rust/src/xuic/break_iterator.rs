//! XUIC break iteration service (ICU `ubrk` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

use crate::segmentation::{BoundaryType, Segment, Segmenter};
use crate::system::EncodingSystem;
use crate::xuic::XuicStatus;

/// Iterator over the segments of one byte stream.
pub struct BreakIterator<'a> {
    segmenter: Segmenter<'a>,
    boundary_type: BoundaryType,
}

impl<'a> BreakIterator<'a> {
    /// Decode `data` and prepare the segmenter for `boundary_type`.
    pub fn new(
        system: &'a dyn EncodingSystem,
        data: &[u8],
        boundary_type: BoundaryType,
    ) -> Result<Self, XuicStatus> {
        let segmenter =
            Segmenter::new(system, data, boundary_type).map_err(XuicStatus::from)?;
        Ok(Self {
            segmenter,
            boundary_type,
        })
    }

    /// Advance to the next segment; `None` at the end.
    pub fn next(&mut self) -> Option<Segment> {
        self.segmenter.next_segment()
    }

    /// Boundary type of this iterator.
    pub fn boundary_type(&self) -> BoundaryType {
        self.boundary_type
    }

    /// Encoding system of this iterator.
    pub fn system(&self) -> &'a dyn EncodingSystem {
        self.segmenter.system()
    }
}
