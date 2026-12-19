use crate::{Result, config::Provider};
use reqwest::{
    Client,
    header::HeaderValue,
    multipart::{Form, Part},
    redirect::Policy,
};
use serde_json::Value;
use std::{process::Stdio, time::Duration};
use tokio::{io::AsyncReadExt, process::Command};
use tokio_util::sync::CancellationToken;
use zeroize::Zeroizing;

pub const MOCK_TEXT: &str = "VIKI – synthetischer Test. Grüße 👋";
const MAX_RESPONSE: usize = 1_048_576;

pub fn fields(
    provider: &Provider,
    language: Option<&str>,
    vocabulary: &[String],
) -> Result<Vec<(String, String)>> {
    let mut fields = vec![("model".into(), provider.model.clone())];
    if let Some(language) = language {
        if language.is_empty()
            || language.len() > 63
            || !language
                .bytes()
                .all(|b| b.is_ascii_alphanumeric() || b == b'-')
        {
            return Err("unsupported");
        }
        match provider.language_parameter.as_str() {
            "language" => fields.push(("language".into(), language.into())),
            "languages" => fields.push((
                "languages".into(),
                serde_json::json!([language]).to_string(),
            )),
            _ => return Err("unsupported"),
        }
    }
    if vocabulary.len() > 500
        || vocabulary
            .iter()
            .any(|term| term.is_empty() || term.chars().count() > 200)
    {
        return Err("unsupported");
    }
    if !vocabulary.is_empty() {
        match provider.vocabulary_parameter.as_str() {
            "prompt" => fields.push(("prompt".into(), vocabulary.join(", "))),
            "keywords" => {
                fields.push(("keywords".into(), serde_json::json!(vocabulary).to_string()))
            }
            _ => return Err("unsupported"),
        }
    }
    Ok(fields)
}

pub fn response(status: u16, bytes: &[u8]) -> Result<Zeroizing<String>> {
    match status {
        200..=299 => (),
        401 | 403 => return Err("authentication"),
        429 => return Err("rate-limited"),
        500..=599 => return Err("network"),
        400 | 413 | 415 | 422 => return Err("invalid-audio"),
        _ => return Err("invalid-response"),
    }
    if bytes.len() > MAX_RESPONSE {
        return Err("invalid-response");
    }
    let json: Value = serde_json::from_slice(bytes).map_err(|_| "invalid-response")?;
    let text = json
        .get("text")
        .and_then(Value::as_str)
        .ok_or("invalid-response")?;
    if text.chars().count() > 100_000 {
        return Err("invalid-response");
    }
    Ok(Zeroizing::new(text.to_owned()))
}

async fn secret(id: &str) -> Result<Zeroizing<String>> {
    let operation = async {
        let mut child = Command::new("secret-tool")
            .args(["lookup", "application", "viki", "provider", id])
            .stdin(Stdio::null())
            .stdout(Stdio::piped())
            .stderr(Stdio::null())
            .kill_on_drop(true)
            .spawn()
            .map_err(|_| "authentication")?;
        let mut output = Zeroizing::new(Vec::new());
        child
            .stdout
            .take()
            .ok_or("authentication")?
            .take(8193)
            .read_to_end(&mut output)
            .await
            .map_err(|_| "authentication")?;
        if output.len() > 8192 {
            return Err("authentication");
        }
        let status = child.wait().await.map_err(|_| "authentication")?;
        let value = std::str::from_utf8(&output)
            .map_err(|_| "authentication")?
            .trim();
        if !status.success() || value.is_empty() {
            return Err("authentication");
        }
        Ok(Zeroizing::new(value.to_owned()))
    };
    tokio::time::timeout(Duration::from_secs(15), operation)
        .await
        .map_err(|_| "authentication")?
}

pub async fn transcribe(
    provider: &Provider,
    audio: Zeroizing<Vec<u8>>,
    language: Option<&str>,
    vocabulary: &[String],
    cancel: &CancellationToken,
) -> Result<Zeroizing<String>> {
    provider.validate()?;
    let request_fields = fields(provider, language, vocabulary)?;
    if audio.len() < 46
        || audio.len() > provider.max_audio_bytes
        || !provider
            .audio_mime_types
            .iter()
            .any(|mime| mime == "audio/wav")
    {
        return Err("invalid-audio");
    }
    if cancel.is_cancelled() {
        return Err("cancelled");
    }
    if provider.kind == "mock" {
        return Ok(Zeroizing::new(MOCK_TEXT.to_owned()));
    }
    let operation = async {
        let client = Client::builder()
            .redirect(Policy::none())
            .referer(false)
            .no_proxy()
            .retry(reqwest::retry::never())
            .timeout(Duration::from_millis(provider.timeout_ms))
            .connect_timeout(Duration::from_secs(10))
            .build()
            .map_err(|_| "network")?;
        // Explicit allowlist; no serialization of local request/session/context objects.
        let mut form = Form::new();
        for (name, value) in request_fields {
            form = form.text(name, value);
        }
        let part = Part::bytes(audio.to_vec())
            .file_name("recording.wav")
            .mime_str("audio/wav")
            .map_err(|_| "invalid-audio")?;
        let mut request = client
            .post(&provider.endpoint)
            .multipart(form.part("file", part));
        if provider.auth == "bearer" {
            let key = secret(&provider.id).await?;
            let header_text = Zeroizing::new(format!("Bearer {}", key.as_str()));
            let mut value = HeaderValue::from_str(&header_text).map_err(|_| "authentication")?;
            value.set_sensitive(true);
            request = request.header(reqwest::header::AUTHORIZATION, value);
        }
        let mut reply = request.send().await.map_err(|error| {
            if error.is_timeout() {
                "timeout"
            } else {
                "network"
            }
        })?;
        let status = reply.status().as_u16();
        if !(200..300).contains(&status) {
            return response(status, &[]);
        }
        if reply
            .content_length()
            .is_some_and(|size| size > MAX_RESPONSE as u64)
        {
            return Err("invalid-response");
        }
        let mut bytes = Zeroizing::new(Vec::new());
        while let Some(chunk) = reply.chunk().await.map_err(|error| {
            if error.is_timeout() {
                "timeout"
            } else {
                "network"
            }
        })? {
            if bytes.len() + chunk.len() > MAX_RESPONSE {
                return Err("invalid-response");
            }
            bytes.extend_from_slice(&chunk);
        }
        response(status, &bytes)
    };
    tokio::select! {
        biased;
        _ = cancel.cancelled() => Err("cancelled"),
        result = tokio::time::timeout(Duration::from_millis(provider.timeout_ms), operation) => result.map_err(|_| "timeout")?,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn config() -> Provider {
        serde_json::from_str(include_str!(
            "../../../shared/providers/openai.example.json"
        ))
        .unwrap()
    }
    #[test]
    fn request_allowlist_uses_only_configured_hints() {
        assert_eq!(
            fields(&config(), Some("de"), &["VIKI".into()]).unwrap(),
            vec![
                ("model".into(), "gpt-transcribe".into()),
                ("languages".into(), "[\"de\"]".into()),
                ("keywords".into(), "[\"VIKI\"]".into())
            ]
        );
        assert_eq!(fields(&config(), None, &[]).unwrap().len(), 1);
        let mut p = config();
        p.language_parameter = "unsupported".into();
        assert_eq!(fields(&p, Some("de"), &[]).unwrap_err(), "unsupported");
    }
    #[test]
    fn responses_preserve_text_and_reject_unbounded_or_malformed_data() {
        assert_eq!(
            response(200, "{\"text\":\"Grüße 👋\\n\"}".as_bytes())
                .unwrap()
                .as_str(),
            "Grüße 👋\n"
        );
        assert_eq!(response(200, b"{\"text\":\"\"}").unwrap().as_str(), "");
        for data in [b"{}".as_slice(), b"{\"text\":42}", b"not json"] {
            assert!(response(200, data).is_err());
        }
        assert!(response(200, &vec![b' '; MAX_RESPONSE + 1]).is_err());
        assert!(
            response(
                200,
                serde_json::json!({"text": "x".repeat(100001)})
                    .to_string()
                    .as_bytes()
            )
            .is_err()
        );
    }
    #[test]
    fn http_errors_are_redacted_and_redirects_rejected() {
        for (status, code) in [
            (401, "authentication"),
            (403, "authentication"),
            (429, "rate-limited"),
            (503, "network"),
            (413, "invalid-audio"),
            (302, "invalid-response"),
        ] {
            assert_eq!(
                response(status, b"synthetic-private-error-body").unwrap_err(),
                code
            );
        }
    }
    #[tokio::test]
    async fn mock_never_needs_credentials_or_network() {
        let p: Provider =
            serde_json::from_str(include_str!("../../../shared/providers/mock.json")).unwrap();
        let cancel = CancellationToken::new();
        assert_eq!(
            transcribe(&p, crate::audio::wav(&[0; 32]), None, &[], &cancel)
                .await
                .unwrap()
                .as_str(),
            MOCK_TEXT
        );
        cancel.cancel();
        assert_eq!(
            transcribe(&p, crate::audio::wav(&[0; 32]), None, &[], &cancel)
                .await
                .unwrap_err(),
            "cancelled"
        );
    }
    #[tokio::test]
    async fn local_transport_posts_only_allowed_fields_and_never_follows_redirects() {
        use tokio::{
            io::{AsyncReadExt, AsyncWriteExt},
            net::TcpListener,
        };
        for status in [200, 307, 429] {
            let socket = TcpListener::bind("127.0.0.1:0").await.unwrap();
            let mut p: Provider =
                serde_json::from_str(include_str!("../../../shared/providers/local.example.json"))
                    .unwrap();
            p.endpoint = format!("http://{}/transcribe", socket.local_addr().unwrap());
            p.timeout_ms = 2000;
            let server = tokio::spawn(async move {
                let (mut client, _) = socket.accept().await.unwrap();
                let mut packet = vec![];
                loop {
                    let mut buf = [0; 4096];
                    let n = client.read(&mut buf).await.unwrap();
                    assert!(n > 0 && packet.len() < 100000);
                    packet.extend_from_slice(&buf[..n]);
                    let Some(end) = packet.windows(4).position(|w| w == b"\r\n\r\n") else {
                        continue;
                    };
                    let header = std::str::from_utf8(&packet[..end]).unwrap().to_lowercase();
                    let size: usize = header
                        .lines()
                        .find_map(|s| s.strip_prefix("content-length: "))
                        .unwrap()
                        .parse()
                        .unwrap();
                    if packet.len() >= end + 4 + size {
                        break;
                    }
                }
                let request = String::from_utf8_lossy(&packet);
                assert!(request.starts_with("POST /transcribe HTTP/1.1"));
                assert!(!request.to_lowercase().contains("authorization:"));
                assert_eq!(
                    request.matches("Content-Disposition: form-data;").count(),
                    3
                );
                for name in ["model", "language", "file"] {
                    assert!(request.contains(&format!("name=\"{name}\"")));
                }
                assert!(request.contains("RIFF"));
                let body = r#"{"text":"synthetic"}"#;
                let reply = format!(
                    "HTTP/1.1 {status} Test\r\nLocation: /other\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{body}",
                    body.len()
                );
                client.write_all(reply.as_bytes()).await.unwrap();
                assert!(
                    tokio::time::timeout(Duration::from_millis(100), socket.accept())
                        .await
                        .is_err()
                );
            });
            let result = transcribe(
                &p,
                crate::audio::wav(&[0; 32]),
                Some("de"),
                &[],
                &CancellationToken::new(),
            )
            .await;
            tokio::time::timeout(Duration::from_secs(3), server)
                .await
                .unwrap()
                .unwrap();
            match status {
                200 => assert_eq!(result.unwrap().as_str(), "synthetic"),
                307 => assert_eq!(result.unwrap_err(), "invalid-response"),
                _ => assert_eq!(result.unwrap_err(), "rate-limited"),
            }
        }
    }
}
