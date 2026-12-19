//! Shared application messages; protocol identifiers and transcript content stay unchanged.
use serde::Deserialize;
use std::{collections::HashMap, sync::OnceLock};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Locale {
    English,
    German,
}

#[derive(Deserialize)]
struct Catalog {
    messages: HashMap<String, String>,
}

fn catalog(locale: Locale) -> &'static Catalog {
    static ENGLISH: OnceLock<Catalog> = OnceLock::new();
    static GERMAN: OnceLock<Catalog> = OnceLock::new();
    match locale {
        Locale::English => ENGLISH.get_or_init(|| {
            serde_json::from_str(include_str!("../../../shared/locales/en.json"))
                .expect("validated English message catalog")
        }),
        Locale::German => GERMAN.get_or_init(|| {
            serde_json::from_str(include_str!("../../../shared/locales/de.json"))
                .expect("validated German message catalog")
        }),
    }
}

fn lookup<'a>(selected: &'a Catalog, english: &'a Catalog, key: &str) -> Option<&'a str> {
    selected
        .messages
        .get(key)
        .filter(|text| !text.trim().is_empty())
        .or_else(|| english.messages.get(key))
        .map(String::as_str)
}

impl Locale {
    pub fn from_name(name: &str) -> Self {
        match name.trim().split(['-', '_', '.', '@']).next() {
            Some(language) if language.eq_ignore_ascii_case("de") => Self::German,
            _ => Self::English,
        }
    }

    pub fn from_preferences<'a>(values: impl IntoIterator<Item = &'a str>) -> Self {
        values
            .into_iter()
            .find(|value| !value.trim().is_empty())
            .map(Self::from_name)
            .unwrap_or(Self::English)
    }

    pub fn current() -> Self {
        let values = ["VIKI_UI_LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"]
            .map(|name| std::env::var(name).unwrap_or_default());
        Self::from_preferences(values.iter().map(String::as_str))
    }

    pub fn text(self, key: &str) -> &'static str {
        lookup(catalog(self), catalog(Self::English), key).unwrap_or("Unknown message")
    }

    pub fn error(self, code: &str) -> &'static str {
        self.text(&format!("error.{code}"))
    }

    pub fn state(self, code: &str) -> &'static str {
        self.text(&format!("state.{code}"))
    }

    /// D-Bus diagnostics retain stable keys/codes; localize only their CLI presentation.
    pub fn diagnostic<'a>(self, key: &str, value: &'a str) -> &'a str {
        if value.starts_with("diag.") {
            self.text(value)
        } else if key == "state" {
            self.state(value)
        } else if key == "last-error" || (key == "api-config" && value != "none") {
            self.error(value)
        } else {
            value
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn locale_selection_honors_precedence_and_english_fallback() {
        assert_eq!(
            Locale::from_preferences(["", "de_CH.UTF-8", "en"]),
            Locale::German
        );
        assert_eq!(Locale::from_preferences(["C", "de_DE"]), Locale::English);
        assert_eq!(Locale::from_preferences(["fr-FR", "de"]), Locale::English);
        assert_eq!(Locale::from_preferences(["en-US", "de"]), Locale::English);
        assert_eq!(Locale::from_preferences([]), Locale::English);
        assert_eq!(Locale::from_name("DE-at@variant"), Locale::German);
    }

    #[test]
    fn catalogs_have_matching_nonempty_messages() {
        let english = catalog(Locale::English);
        let german = catalog(Locale::German);
        assert_eq!(english.messages.len(), german.messages.len());
        for key in english.messages.keys() {
            assert!(
                !german.messages.get(key).unwrap().trim().is_empty(),
                "{key}"
            );
            assert!(!english.messages[key].trim().is_empty(), "{key}");
        }
    }

    #[test]
    fn translated_presentation_keeps_opaque_values_unchanged() {
        assert_eq!(Locale::English.text("notice.recording"), "VIKI: Recording");
        assert_eq!(
            Locale::German.text("notice.recording"),
            "VIKI: Aufnahme läuft"
        );
        assert_eq!(Locale::German.diagnostic("state", "recording"), "Aufnahme");
        assert_eq!(Locale::German.diagnostic("version", "0.0.1"), "0.0.1");
        assert_eq!(
            Locale::German.diagnostic("last-error", "timeout"),
            Locale::German.error("timeout")
        );
        assert_eq!(
            Locale::German.diagnostic("mode", "diag.demo"),
            Locale::German.text("diag.demo")
        );
    }

    #[test]
    fn missing_or_blank_translation_always_uses_english() {
        let selected = Catalog {
            messages: HashMap::from([("blank".into(), " ".into())]),
        };
        let english = Catalog {
            messages: HashMap::from([
                ("missing".into(), "English fallback".into()),
                ("blank".into(), "English message".into()),
            ]),
        };
        assert_eq!(
            lookup(&selected, &english, "missing"),
            Some("English fallback")
        );
        assert_eq!(
            lookup(&selected, &english, "blank"),
            Some("English message")
        );
    }
}
