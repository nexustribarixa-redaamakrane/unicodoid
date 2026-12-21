//! XUIC resource bundle service (ICU `ures` counterpart).

#[cfg(not(feature = "std"))]
#[allow(unused_imports)]
use alloc::{borrow::ToOwned, boxed::Box, string::{String, ToString}, vec::Vec};

/// Resource value kinds.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ResourceType {
    None,
    Str,
    Int,
}

#[derive(Debug, Clone, PartialEq, Eq)]
enum Value {
    Str(String),
    Int(i64),
}

/// Typed key/value bundle with insertion-order entries.
#[derive(Debug, Clone, Default)]
pub struct ResourceBundle {
    entries: Vec<(String, Value)>,
}

impl ResourceBundle {
    /// Create an empty bundle.
    pub fn new() -> Self {
        Self::default()
    }

    /// Set (or replace) a string entry.
    pub fn put_string(&mut self, key: &str, value: &str) {
        self.put(key, Value::Str(value.to_owned()));
    }

    /// Set (or replace) an integer entry.
    pub fn put_int(&mut self, key: &str, value: i64) {
        self.put(key, Value::Int(value));
    }

    fn put(&mut self, key: &str, value: Value) {
        match self.entries.iter_mut().find(|(k, _)| k == key) {
            Some(entry) => entry.1 = value,
            None => self.entries.push((key.to_owned(), value)),
        }
    }

    /// Kind of an entry ([`ResourceType::None`] when absent).
    pub fn resource_type(&self, key: &str) -> ResourceType {
        match self.find(key) {
            Some(Value::Str(_)) => ResourceType::Str,
            Some(Value::Int(_)) => ResourceType::Int,
            None => ResourceType::None,
        }
    }

    /// String entry, or `fallback` when absent or not a string.
    pub fn get_string<'a>(&'a self, key: &str, fallback: &'a str) -> &'a str {
        match self.find(key) {
            Some(Value::Str(value)) => value,
            _ => fallback,
        }
    }

    /// Integer entry, or `None` when absent or not an integer.
    pub fn get_int(&self, key: &str) -> Option<i64> {
        match self.find(key) {
            Some(Value::Int(value)) => Some(*value),
            _ => None,
        }
    }

    /// Number of entries.
    pub fn count(&self) -> usize {
        self.entries.len()
    }

    fn find(&self, key: &str) -> Option<&Value> {
        self.entries
            .iter()
            .find(|(k, _)| k == key)
            .map(|(_, value)| value)
    }
}
