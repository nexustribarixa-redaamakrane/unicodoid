//! Extensible service registry: the Rust port of `xuic_core`'s registry.
//!
//! Factories are type-erased closures; a later registration for the same
//! (kind, id) replaces the earlier one, and opening without a match falls
//! back to the family's built-in default.

use core::any::Any;

#[cfg(not(feature = "std"))]
use alloc::{boxed::Box, string::String, vec::Vec};

use crate::normalization::NormalizationForm;
use crate::system::EncodingSystem;

use super::{Normalizer, XuicServiceKind, XuicStatus};

/// Capacity of the registry, shared with the C reference.
const MAX_SERVICES: usize = 64;

/// A service handle opened through the registry (the analog of the C `void*`).
pub enum Service<'a> {
    /// Stateless service: the handle is the encoding system itself.
    System(&'a dyn EncodingSystem),
    /// Normalization service.
    Normalizer(Normalizer<'a>),
    /// Application-defined service.
    Custom(Box<dyn Any>),
}

impl Service<'_> {
    /// True when the handle is the built-in system default.
    pub fn is_system(&self) -> bool {
        matches!(self, Service::System(_))
    }
}

/// Factory for a registered service.
pub type ServiceFactory = Box<
    dyn for<'a> Fn(
        &'a dyn EncodingSystem,
        Option<&dyn Any>,
    ) -> Result<Service<'a>, XuicStatus>,
>;

struct Entry {
    kind: XuicServiceKind,
    id: String,
    factory: ServiceFactory,
}

/// Extensible service registry with the C reference's semantics.
#[derive(Default)]
pub struct Registry {
    entries: Vec<Entry>,
}

impl Registry {
    /// Empty registry.
    pub fn new() -> Self {
        Self::default()
    }

    /// Register a factory for a service id. A later registration for the
    /// same (kind, id) replaces the earlier one.
    pub fn register(
        &mut self,
        kind: XuicServiceKind,
        id: impl Into<String>,
        factory: ServiceFactory,
    ) -> Result<(), XuicStatus> {
        let id = id.into();
        for entry in &mut self.entries {
            if entry.kind == kind && entry.id == id {
                entry.factory = factory; // replace
                return Ok(());
            }
        }
        if self.entries.len() >= MAX_SERVICES {
            return Err(XuicStatus::Unsupported);
        }
        self.entries.push(Entry { kind, id, factory });
        Ok(())
    }

    /// Open a service by id, or the built-in default of its family.
    pub fn open<'a>(
        &self,
        kind: XuicServiceKind,
        id: Option<&str>,
        system: &'a dyn EncodingSystem,
        options: Option<&dyn Any>,
    ) -> Result<Service<'a>, XuicStatus> {
        if let Some(id) = id {
            for entry in &self.entries {
                if entry.kind == kind && entry.id == id {
                    return (entry.factory)(system, options);
                }
            }
        }
        Self::open_default(kind, system, options)
    }

    /// Remove every registration (built-in defaults remain).
    pub fn reset(&mut self) {
        self.entries.clear();
    }

    /// Number of registered factories (excluding built-in defaults).
    pub fn len(&self) -> usize {
        self.entries.len()
    }

    /// True when nothing is registered.
    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }

    fn open_default<'a>(
        kind: XuicServiceKind,
        system: &'a dyn EncodingSystem,
        options: Option<&dyn Any>,
    ) -> Result<Service<'a>, XuicStatus> {
        match kind {
            XuicServiceKind::Property => Ok(Service::System(system)),
            XuicServiceKind::Normalizer => {
                let form = options
                    .and_then(|options| options.downcast_ref::<NormalizationForm>().copied())
                    .ok_or(XuicStatus::InvalidArgument)?;
                Ok(Service::Normalizer(Normalizer::new(system, form)?))
            }
            _ => Err(XuicStatus::Unsupported),
        }
    }
}
