//! XUIC port: ICU-shaped services over Unicodoid encoding systems.
//!
//! Mirrors the C XUIC surface as a Rust module tree:
//!
//! * [`CharacterProperties`] - `uchar` character properties,
//! * [`Normalizer`] - `unorm2` normalization,
//! * [`Converter`] - `ucnv` conversion between encoding systems,
//! * [`Set`] - `uset` 64-bit range set algebra,
//! * [`Collator`] - `ucol` collation,
//! * [`BreakIterator`] - `ubrk` segmentation,
//! * [`ResourceBundle`] - `ures` typed resource bundles,
//! * [`NumberFormatter`], [`DateFormatter`], [`MessageFormatter`] - formatting,
//! * [`Calendar`] - `ucal` calendar data,
//! * [`Regex`] - `uregex` property escapes,
//! * [`Idna`] - `uidna` UTS #46 processing,
//! * [`Spoof`] - `uspoof` confusables,
//! * [`Transliterator`] - `utrans` rule-based transliteration.
//!
//! Each service wraps the matching Unicodoid SDK algorithm; no Unicode
//! algorithm is reimplemented here.

mod break_iterator;
mod calendar;
mod collator;
mod converter;
mod date;
mod idna;
mod message;
mod number;
mod property;
mod regex;
mod registry;
mod resource_bundle;
mod set;
mod spoof;
mod transliterator;

pub use break_iterator::BreakIterator;
pub use calendar::Calendar;
pub use collator::Collator;
pub use converter::Converter;
pub use date::{DateFormatter, DateTime, DEFAULT_DATE_PATTERN};
pub use idna::{Idna, LabelInfo};
pub use message::MessageFormatter;
pub use number::NumberFormatter;
pub use property::CharacterProperties;
pub use regex::Regex;
pub use registry::{Registry, Service, ServiceFactory};
pub use resource_bundle::{ResourceBundle, ResourceType};
pub use set::Set;
pub use spoof::Spoof;
pub use transliterator::Transliterator;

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
            Status::UnmappableChar | Status::NotFound => XuicStatus::NotFound,
            Status::InvalidParam | Status::InvalidCodeUnit | Status::IncompleteSequence => {
                XuicStatus::InvalidArgument
            }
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

#[cfg(test)]
mod tests {
    use super::*;
    use crate::systems::utf16::utf16le;
    use crate::systems::{ascii, utf8};
    use crate::properties::Category;
    use crate::segmentation::BoundaryType;
    use crate::uts::uts10::CollationOptions;
    use crate::uts::uts46;

    #[test]
    fn status_names_and_kinds() {
        assert_eq!(XUIC_VERSION, "0.1.0");
        assert_eq!(XuicStatus::NotFound.name(), "not found");
        assert_eq!(XuicStatus::from(Status::UnmappableChar), XuicStatus::NotFound);
        assert_eq!(XuicServiceKind::Normalizer.name(), "normalizer");
    }

    #[test]
    fn registry() {
        let mut registry = Registry::new();
        assert!(registry.is_empty());
        registry
            .register(
                XuicServiceKind::Property,
                "custom",
                Box::new(|system, _options| Ok(Service::System(system))),
            )
            .unwrap();
        assert_eq!(registry.len(), 1);
        let service = registry
            .open(XuicServiceKind::Property, Some("custom"), utf8::system(), None)
            .unwrap();
        assert!(matches!(
            service,
            Service::System(system) if system.id() == utf8::system().id()
        ));
        // Re-registration replaces instead of growing the registry.
        registry
            .register(
                XuicServiceKind::Property,
                "custom",
                Box::new(|system, _options| Ok(Service::System(system))),
            )
            .unwrap();
        assert_eq!(registry.len(), 1);
        registry.reset();
        assert!(registry.is_empty());

        // Built-in defaults.
        let property = registry
            .open(XuicServiceKind::Property, None, utf8::system(), None)
            .unwrap();
        assert!(property.is_system());
        let form = NormalizationForm::Nfc;
        let normalizer = registry
            .open(XuicServiceKind::Normalizer, None, utf8::system(), Some(&form))
            .unwrap();
        assert!(matches!(normalizer, Service::Normalizer(_)));
        assert!(matches!(
            registry.open(XuicServiceKind::Normalizer, None, utf8::system(), None),
            Err(XuicStatus::InvalidArgument)
        ));
        assert!(matches!(
            registry.open(XuicServiceKind::Collator, None, utf8::system(), None),
            Err(XuicStatus::Unsupported)
        ));

        // Capacity is 64 factories, like the C reference.
        let mut full = Registry::new();
        for i in 0..64 {
            full.register(
                XuicServiceKind::Set,
                format!("s{i}"),
                Box::new(|system, _options| Ok(Service::System(system))),
            )
            .unwrap();
        }
        assert!(matches!(
            full.register(
                XuicServiceKind::Set,
                "overflow",
                Box::new(|system, _options| Ok(Service::System(system))),
            ),
            Err(XuicStatus::Unsupported)
        ));
    }

    #[test]
    fn normalizer_round_trip() {
        let normalizer =
            Normalizer::new(utf8::system(), NormalizationForm::Nfc).expect("normalizer");
        let input = [0x41, 0xCC, 0x81];
        let out = normalizer.normalize(&input).expect("normalize");
        assert_eq!(out, [0xC3, 0x81]);
        assert!(normalizer.is_normalized(&out));
        assert!(!normalizer.is_normalized(&input));
        assert_eq!(normalizer.form(), NormalizationForm::Nfc);
        assert!(Normalizer::new(utf8::system(), NormalizationForm::Custom).is_err());
    }

    #[test]
    fn properties() {
        let props = CharacterProperties::new(utf8::system());
        assert_eq!(props.general_category('A' as u64).unwrap(), Category::UppercaseLetter);
        assert!(props.is_alphabetic('A' as u64).unwrap());
        assert!(!props.is_whitespace('A' as u64).unwrap());
        assert!(props.is_whitespace(' ' as u64).unwrap());
        assert_eq!(props.to_uppercase('a' as u64).unwrap(), 'A' as u64);
        assert_eq!(props.to_lowercase('A' as u64).unwrap(), 'a' as u64);
        assert_eq!(props.combining_class(0x0301).unwrap(), 230);
        assert!(props.general_category(0x110000).is_err());
    }

    #[test]
    fn converter_round_trip() {
        let forward = Converter::new(utf8::system(), utf16le());
        let text = [0x41u8, 0xE5, 0xAD, 0x97];
        let utf16 = forward.convert(&text).expect("to utf16");
        assert_eq!(utf16, [0x41, 0x00, 0x57, 0x5B]);
        assert_eq!(forward.from().id(), utf8::system().id());
        assert_eq!(forward.to().id(), utf16le().id());

        let reverse = Converter::new(utf16le(), utf8::system());
        assert_eq!(reverse.convert(&utf16).unwrap(), text);

        let mut small = [0u8; 1];
        assert_eq!(
            forward.convert_into(&text, &mut small),
            Err(XuicStatus::BufferTooSmall)
        );

        let to_ascii = Converter::new(utf8::system(), ascii::system());
        let accented = [0xC3u8, 0xA9];
        assert_eq!(to_ascii.convert(&accented), Err(XuicStatus::NotFound));
    }

    #[test]
    fn set_algebra() {
        let mut set = Set::new();
        set.add(0x41);
        set.add_range(0x110000, 0x11FFFF).unwrap();
        assert!(set.contains(0x41));
        assert!(set.contains(0x110005));
        assert!(!set.contains(0x42));
        assert_eq!(set.range_count(), 2);
        assert_eq!(set.size(), 1 + 0x10000);

        set.add(0x42);
        set.add_range(0x43, 0x100).unwrap();
        assert_eq!(set.range_count(), 2);
        set.add_range(0x10FFFF, 0x10FFFF).unwrap(); // adjacent
        assert_eq!(set.range_count(), 2);
        set.remove_range(0x110000, 0x11000F).unwrap();
        assert!(!set.contains(0x110000));
        assert!(set.contains(0x110010));
        set.add_range(u64::MAX, u64::MAX).unwrap();
        assert!(set.contains(u64::MAX));
        assert_eq!(set.range_at(0), Some((0x41, 0x100)));
        assert_eq!(set.range_at(set.range_count()), None);

        let mut other = Set::new();
        other.add_range(0x41, 0x100).unwrap();
        set.intersect(&other);
        assert!(set.contains(0x41));
        assert!(!set.contains(0x110010));

        set.complement(0x40, 0x50).unwrap();
        assert!(!set.contains(0x41));
        assert!(set.contains(0x40));
        assert!(!set.contains(0x50));
        assert!(set.add_range(2, 1).is_err());
    }

    #[test]
    fn collator() {
        let collator = Collator::new(utf8::system()).expect("collator");
        assert!(collator.compare(b"a", b"b").unwrap() < 0);
        assert_eq!(collator.compare(b"a", b"a").unwrap(), 0);
        let key_a = collator.sort_key(b"a").unwrap();
        let key_b = collator.sort_key(b"b").unwrap();
        assert!(!key_a.is_empty() && !key_b.is_empty());
        let n = key_a.len().min(key_b.len());
        assert!(key_a[..n] < key_b[..n]);

        let mut options = CollationOptions::default();
        options.numeric_ordering = true;
        assert!(Collator::with_options(utf8::system(), options).is_ok());
        assert!(Collator::new(crate::systems::custom_conlang::system()).is_err());
    }

    #[test]
    fn break_iterator() {
        let mut iterator =
            BreakIterator::new(utf8::system(), b"ab cd", BoundaryType::Word).expect("iterator");
        assert_eq!(iterator.boundary_type(), BoundaryType::Word);
        let mut segments = 0;
        while iterator.next().is_some() {
            segments += 1;
        }
        assert!(segments > 0);
    }

    #[test]
    fn resource_bundle() {
        let mut bundle = ResourceBundle::new();
        bundle.put_string("locale", "en-US");
        bundle.put_int("version", 18);
        bundle.put_string("locale", "fr-FR");
        assert_eq!(bundle.count(), 2);
        assert_eq!(bundle.get_string("locale", "?"), "fr-FR");
        assert_eq!(bundle.get_string("missing", "?"), "?");
        assert_eq!(bundle.get_int("version"), Some(18));
        assert_eq!(bundle.get_int("locale"), None);
        assert_eq!(bundle.resource_type("locale"), ResourceType::Str);
        assert_eq!(bundle.resource_type("missing"), ResourceType::None);
    }

    #[test]
    fn number_formatting() {
        let formatter = NumberFormatter::new(Some("en"));
        assert_eq!(formatter.group_separator(), ",");
        assert_eq!(formatter.decimal_separator(), ".");
        assert_eq!(formatter.format_int64(1234567), "1,234,567");
        assert_eq!(formatter.format_int64(-42), "-42");
        assert_eq!(formatter.format_int64(0), "0");
        assert_eq!(formatter.format_int64(i64::MIN).starts_with('-'), true);
        let german = NumberFormatter::new(Some("DE"));
        assert_eq!(german.group_separator(), ".");
        assert_eq!(german.format_int64(1234567), "1.234.567");
    }

    #[test]
    fn date_formatting() {
        let formatter = DateFormatter::new(Some("en"), Some("yyyy-MM-dd"));
        let dt = DateTime { year: 2026, month: 12, day: 20, hour: 13, minute: 45, second: 7 };
        assert_eq!(formatter.pattern(), "yyyy-MM-dd");
        assert!(!formatter.calendar().is_empty());
        assert_eq!(formatter.format(&dt), "2026-12-20");
        let defaults = DateFormatter::new(None, None);
        assert_eq!(defaults.format(&dt), "2026-12-20 13:45:07");
        assert_eq!(defaults.pattern(), DEFAULT_DATE_PATTERN);
    }

    #[test]
    fn message_formatting() {
        let message = MessageFormatter::new(Some("en"), "Hello {0}, you have {1} items");
        assert_eq!(message.locale(), "en");
        assert_eq!(message.format(&[42, 3]).unwrap(), "Hello 42, you have 3 items");
        assert_eq!(message.format(&[42]), Err(XuicStatus::InvalidArgument));
        let quoted = MessageFormatter::new(Some("en"), "'{0}' and {0}");
        assert_eq!(quoted.format(&[7]).unwrap(), "{0} and 7");
    }

    #[test]
    fn calendar() {
        let calendar = Calendar::new(Some("en"));
        assert!(!calendar.calendar().is_empty());
        assert!((0..=6).contains(&calendar.first_day_of_week()));
        assert_eq!(calendar.month_count(), 12);
        assert_eq!(calendar.days_in_month(2, false), 28);
        assert_eq!(calendar.days_in_month(2, true), 29);
        assert_eq!(Calendar::new(None).calendar(), "gregory");
    }

    #[test]
    fn regex_property_escapes() {
        let regex = Regex::new("\\p{Lu}").expect("regex");
        assert_eq!(regex.pattern(), "\\p{Lu}");
        assert!(regex.matches(utf8::system(), 'A' as u64).unwrap());
        assert!(!regex.matches(utf8::system(), 'a' as u64).unwrap());
        assert!(Regex::new("not an escape").is_err());

        let negated = Regex::new("\\P{Lu}").expect("negated");
        assert!(negated.matches(utf8::system(), 'a' as u64).unwrap());
        assert!(!negated.matches(utf8::system(), 'A' as u64).unwrap());
        assert_eq!(
            negated.matches(utf8::system(), 0x110000),
            Err(XuicStatus::NotFound)
        );
    }

    #[test]
    fn idna() {
        let idna = Idna::new();
        assert_eq!(idna.disposition('A' as u32), uts46::disp::MAPPED as i32);
        assert_eq!(idna.disposition(0x110000), uts46::disp::DISALLOWED as i32);
        let mapped = idna.map_label(&['a' as u32, 'b' as u32, 'c' as u32]);
        assert_eq!(mapped, ['a' as u32, 'b' as u32, 'c' as u32]);
        let info = idna.label_info(&['a' as u32, 'b' as u32, 'c' as u32]);
        assert!(info.valid);
        assert_eq!(info.mapped_length, mapped.len());
        assert!(info.all_ascii);
        let mut buffer = [0u32; 3];
        assert_eq!(idna.map_label_into(&['A' as u32], &mut buffer), Ok(1));
        assert_eq!(buffer[0], 'a' as u32);
        assert_eq!(idna.map_label_into(&['A' as u32; 4], &mut buffer), Err(XuicStatus::BufferTooSmall));
    }

    #[test]
    fn spoof_and_transliteration() {
        let spoof = Spoof::new();
        assert!(spoof.are_confusable(&['l' as u32], &['l' as u32]));
        let skeleton = spoof.skeleton(&['l' as u32]);
        assert!(!skeleton.is_empty());
        let mut out = [0u32; 8];
        assert_eq!(spoof.skeleton_into(&['l' as u32], &mut out), skeleton.len());

        let mut tr = Transliterator::new("Any-Null");
        assert_eq!(tr.id(), "Any-Null");
        let cafe = ['c' as u32, 'a' as u32, 'f' as u32, 0xE9];
        assert_eq!(tr.transliterate(&cafe), cafe);
        tr.add_rule(0xE9, &['e' as u32]);
        assert_eq!(tr.rule_count(), 1);
        assert_eq!(tr.transliterate(&cafe), ['c' as u32, 'a' as u32, 'f' as u32, 'e' as u32]);
        let mut small = [0u32; 2];
        assert_eq!(tr.transliterate_into(&cafe, &mut small), Err(XuicStatus::BufferTooSmall));
        // Re-adding a rule for the same source replaces it.
        tr.add_rule(0xE9, &['E' as u32]);
        assert_eq!(tr.rule_count(), 1);
        assert_eq!(tr.transliterate(&cafe)[3], 'E' as u32);
    }
}
