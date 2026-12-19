use crate::Result;
use serde::Deserialize;
use std::{net::IpAddr, path::Path};
use url::Url;

#[derive(Clone, Deserialize)]
#[serde(rename_all = "camelCase", deny_unknown_fields)]
pub struct Provider {
    pub schema_version: u32,
    pub id: String,
    pub kind: String,
    pub endpoint: String,
    pub model: String,
    pub auth: String,
    pub language_parameter: String,
    pub vocabulary_parameter: String,
    pub max_audio_bytes: usize,
    pub timeout_ms: u64,
    pub audio_mime_types: Vec<String>,
}

pub fn valid_id(id: &str) -> bool {
    !id.is_empty()
        && id.len() <= 64
        && id.as_bytes()[0].is_ascii_lowercase()
        && id
            .bytes()
            .all(|b| b.is_ascii_lowercase() || b.is_ascii_digit() || b == b'-')
}

impl Provider {
    pub fn demo() -> Self {
        serde_json::from_str(include_str!("../../../shared/providers/mock.json"))
            .expect("bundled mock contract")
    }

    pub async fn load(path: &Path) -> Result<Self> {
        use tokio::io::AsyncReadExt;
        let file = tokio::fs::File::open(path)
            .await
            .map_err(|_| "not-configured")?;
        let mut bytes = Vec::new();
        file.take(65537)
            .read_to_end(&mut bytes)
            .await
            .map_err(|_| "not-configured")?;
        if bytes.len() > 65536 {
            return Err("invalid-config");
        }
        let provider: Self = serde_json::from_slice(&bytes).map_err(|_| "invalid-config")?;
        provider.validate()?;
        Ok(provider)
    }

    pub fn validate(&self) -> Result<()> {
        if self.schema_version != 1
            || !valid_id(&self.id)
            || self.model.is_empty()
            || self.model.chars().count() > 128
            || !(1..=100_000_000).contains(&self.max_audio_bytes)
            || !(1000..=300_000).contains(&self.timeout_ms)
            || !["none", "bearer"].contains(&self.auth.as_str())
            || !["language", "languages", "unsupported"].contains(&self.language_parameter.as_str())
            || !["prompt", "keywords", "unsupported"].contains(&self.vocabulary_parameter.as_str())
            || self.audio_mime_types.is_empty()
            || self.audio_mime_types.iter().any(|mime| {
                ![
                    "audio/wav",
                    "audio/mpeg",
                    "audio/flac",
                    "audio/ogg",
                    "audio/webm",
                    "audio/mp4",
                ]
                .contains(&mime.as_str())
            })
            || self
                .audio_mime_types
                .iter()
                .enumerate()
                .any(|(i, mime)| self.audio_mime_types[..i].contains(mime))
        {
            return Err("invalid-config");
        }
        if self.kind == "mock" {
            return if self.endpoint == "mock://synthetic" && self.auth == "none" {
                Ok(())
            } else {
                Err("invalid-config")
            };
        }
        if self.kind != "openai-compatible" {
            return Err("invalid-config");
        }
        let url = Url::parse(&self.endpoint).map_err(|_| "invalid-config")?;
        if !url.username().is_empty()
            || url.password().is_some()
            || self.endpoint.contains(['?', '#'])
        {
            return Err("invalid-config");
        }
        let host = url.host_str().ok_or("invalid-config")?;
        let loopback = host == "localhost"
            || host
                .trim_matches(['[', ']'])
                .parse::<IpAddr>()
                .is_ok_and(|ip| ip.is_loopback());
        if url.scheme() != "https" && !(url.scheme() == "http" && loopback) {
            return Err("invalid-config");
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn provider() -> Provider {
        serde_json::from_str(include_str!("../../../shared/providers/local.example.json")).unwrap()
    }
    #[test]
    fn shared_provider_fixtures_match_native_validation() {
        for json in [
            include_str!("../../../shared/providers/mock.json"),
            include_str!("../../../shared/providers/openai.example.json"),
            include_str!("../../../shared/providers/local.example.json"),
        ] {
            serde_json::from_str::<Provider>(json)
                .unwrap()
                .validate()
                .unwrap();
        }
        for json in [
            include_str!("../../../shared/testdata/invalid/remote-http.json"),
            include_str!("../../../shared/testdata/invalid/endpoint-credentials.json"),
            include_str!("../../../shared/testdata/invalid/endpoint-query.json"),
        ] {
            assert!(
                serde_json::from_str::<Provider>(json)
                    .unwrap()
                    .validate()
                    .is_err()
            );
        }
    }
    #[test]
    fn loopback_is_not_inferred_from_hostname_prefix() {
        let mut p = provider();
        for endpoint in [
            "http://localhost.attacker.invalid/a",
            "http://192.168.1.1/a",
            "file:///a",
            "https://example.com:99999/a",
        ] {
            p.endpoint = endpoint.into();
            assert!(p.validate().is_err());
        }
        p.endpoint = "http://[::1]:8080/v1/audio/transcriptions".into();
        p.validate().unwrap();
    }
    #[test]
    fn credentials_and_unknown_fields_are_rejected() {
        let value = include_str!("../../../shared/providers/local.example.json")
            .replace("\"auth\":", "\"apiKey\": \"synthetic\", \"auth\":");
        assert!(serde_json::from_str::<Provider>(&value).is_err());
        let mut p = provider();
        p.schema_version = 2;
        assert!(p.validate().is_err());
    }
}
