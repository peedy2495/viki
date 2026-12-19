//! Native Linux adapters for capture, transcription and desktop integration.
pub mod audio;
pub mod config;
pub mod doctor;
pub mod i18n;
pub mod provider;

pub const BUS: &str = "io.github.peedy2495.Viki1";
pub const PATH: &str = "/io/github/peedy2495/Viki1";
pub const INTERFACE: &str = "io.github.peedy2495.Viki1.Control";

/// Stable error codes only: never carry HTTP bodies, secrets or transcript text.
pub type Result<T> = std::result::Result<T, &'static str>;

/// Terminal previews must not execute escape/OSC sequences from provider text.
pub fn terminal_preview(text: &str) -> String {
    text.chars()
        .map(|c| {
            if c.is_control() && c != '\n' && c != '\t' {
                format!("\\u{{{:x}}}", c as u32)
            } else {
                c.to_string()
            }
        })
        .collect()
}

#[cfg(test)]
mod tests {
    #[test]
    fn preview_preserves_unicode_but_neutralizes_terminal_controls() {
        assert_eq!(super::terminal_preview("Grüße 👋\n\t€"), "Grüße 👋\n\t€");
        assert_eq!(
            super::terminal_preview("\x1b]52;x\x07"),
            "\\u{1b}]52;x\\u{7}"
        );
    }
}
