use clap::Parser;
use std::{collections::HashMap, sync::Arc, time::Duration};
use tokio::{io::AsyncWriteExt, sync::Mutex};
use tokio_util::sync::CancellationToken;
use viki_core::{BUS, PATH, Result, audio, config::Provider, provider};
use zbus::{object_server::SignalEmitter, zvariant::OwnedFd};
use zeroize::Zeroizing;

#[derive(Parser)]
#[command(
    version,
    about = "VIKI Linux session service; preview-only development release"
)]
struct Options {
    /// Synthetic audio and transcript; never opens a microphone or network.
    #[arg(long)]
    demo: bool,
    /// Provider configuration without credentials; defaults to $XDG_CONFIG_HOME/viki/provider.json.
    #[arg(long)]
    provider: Option<std::path::PathBuf>,
    /// Fixed provider language hint; otherwise automatic detection.
    #[arg(long)]
    language: Option<String>,
    #[arg(long, default_value_t = 60, value_parser = clap::value_parser!(u64).range(1..=600))]
    max_seconds: u64,
}

struct State {
    phase: &'static str,
    id: String,
    error: &'static str,
    stop: CancellationToken,
    cancel: CancellationToken,
    preview: Option<Zeroizing<String>>,
    notification: u32,
}

impl Default for State {
    fn default() -> Self {
        Self {
            phase: "idle",
            id: String::new(),
            error: "none",
            stop: CancellationToken::new(),
            cancel: CancellationToken::new(),
            preview: None,
            notification: 0,
        }
    }
}

#[derive(Clone)]
struct Engine {
    state: Arc<Mutex<State>>,
    provider: Option<Provider>,
    config_error: &'static str,
    demo: bool,
    language: Option<String>,
    max_seconds: u64,
    connection: zbus::Connection,
}

impl Engine {
    async fn notice(&self, replaces: u32, summary: &str, recording: bool) -> Result<u32> {
        let operation = async {
            let proxy = zbus::Proxy::new(
                &self.connection,
                "org.freedesktop.Notifications",
                "/org/freedesktop/Notifications",
                "org.freedesktop.Notifications",
            )
            .await
            .map_err(|_| "notification-unavailable")?;
            let actions: Vec<String> = Vec::new();
            let hints: HashMap<String, zbus::zvariant::OwnedValue> = HashMap::new();
            let body = if recording {
                "Stoppen: vikictl stop · Abbrechen: vikictl cancel"
            } else {
                "VIKI schreibt nicht automatisch in Eingabefelder."
            };
            proxy
                .call(
                    "Notify",
                    &(
                        "VIKI",
                        replaces,
                        "",
                        summary,
                        body,
                        actions,
                        hints,
                        if recording { 0i32 } else { 5000i32 },
                    ),
                )
                .await
                .map_err(|_| "notification-unavailable")
        };
        tokio::time::timeout(Duration::from_secs(3), operation)
            .await
            .map_err(|_| "notification-unavailable")?
    }

    async fn close_notice(&self, id: u32) {
        if id == 0 {
            return;
        }
        let operation = async {
            if let Ok(proxy) = zbus::Proxy::new(
                &self.connection,
                "org.freedesktop.Notifications",
                "/org/freedesktop/Notifications",
                "org.freedesktop.Notifications",
            )
            .await
            {
                let _ = proxy.call::<_, _, ()>("CloseNotification", &(id,)).await;
            }
        };
        let _ = tokio::time::timeout(Duration::from_secs(2), operation).await;
    }

    async fn emit(&self, phase: &str, id: &str) {
        if let Ok(emitter) = SignalEmitter::new(&self.connection, PATH) {
            let _ = Control::state_changed(&emitter, phase, id).await;
        }
    }

    async fn transition(
        &self,
        id: &str,
        phase: &'static str,
        text: Option<Zeroizing<String>>,
        error: &'static str,
    ) -> bool {
        let mut state = self.state.lock().await;
        if state.id != id || state.cancel.is_cancelled() {
            return false;
        }
        state.phase = phase;
        state.preview = text;
        state.error = error;
        let notification = state.notification;
        drop(state);
        if notification != 0 {
            let summary = match phase {
                "transcribing" => "VIKI: Transkription läuft",
                "preview" => "VIKI: Vorschau bereit – vikictl preview",
                _ => "VIKI: Auftrag beendet oder fehlgeschlagen",
            };
            let _ = self.notice(notification, summary, false).await;
        }
        self.emit(phase, id).await;
        true
    }

    async fn start(&self) -> Result<String> {
        let mut state = self.state.lock().await;
        if !["idle", "error", "preview"].contains(&state.phase) {
            return Err("busy");
        }
        let provider = self.provider.clone().ok_or(self.config_error)?;
        let notification = if self.demo {
            0
        } else {
            if !viki_core::doctor::executable("pw-record") {
                return Err("audio-unavailable");
            }
            self.notice(0, "VIKI: Aufnahme läuft", true).await?
        };
        state.cancel.cancel();
        let id = uuid::Uuid::new_v4().to_string();
        let stop = CancellationToken::new();
        let cancel = CancellationToken::new();
        *state = State {
            phase: "recording",
            id: id.clone(),
            error: "none",
            stop: stop.clone(),
            cancel: cancel.clone(),
            preview: None,
            notification,
        };
        drop(state);
        self.emit("recording", &id).await;
        let engine = self.clone();
        let task_id = id.clone();
        tokio::spawn(async move {
            let result = engine.run(&task_id, provider, stop, cancel).await;
            if let Err(code) = result {
                engine.transition(&task_id, "error", None, code).await;
            }
        });
        Ok(id)
    }

    async fn run(
        &self,
        id: &str,
        provider: Provider,
        stop: CancellationToken,
        cancel: CancellationToken,
    ) -> Result<()> {
        let bytes = if self.demo {
            tokio::select! {
                biased;
                _ = cancel.cancelled() => return Err("cancelled"),
                _ = stop.cancelled() => (),
                _ = tokio::time::sleep(Duration::from_secs(self.max_seconds)) => (),
            }
            audio::wav(&[0; 32000])
        } else {
            audio::capture(self.max_seconds, provider.max_audio_bytes, &stop, &cancel).await?
        };
        if !self.transition(id, "transcribing", None, "none").await {
            return Err("cancelled");
        }
        let text =
            provider::transcribe(&provider, bytes, self.language.as_deref(), &[], &cancel).await?;
        if self.transition(id, "preview", Some(text), "none").await {
            // Expire transient previews; no history is persisted.
            let engine = self.clone();
            let id = id.to_owned();
            tokio::spawn(async move {
                tokio::time::sleep(Duration::from_secs(300)).await;
                let mut state = engine.state.lock().await;
                if state.id == id && state.phase == "preview" {
                    state.cancel.cancel();
                    *state = State::default();
                    drop(state);
                    engine.emit("idle", "").await;
                }
            });
        }
        Ok(())
    }

    async fn cancel(&self) {
        let mut state = self.state.lock().await;
        state.cancel.cancel();
        state.stop.cancel();
        let notification = state.notification;
        *state = State::default();
        drop(state);
        self.close_notice(notification).await;
        self.emit("idle", "").await;
    }
}

#[derive(zbus::DBusError, Debug)]
#[zbus(prefix = "io.github.peedy2495.Viki1.Error")]
enum Error {
    Busy(String),
    NotConfigured(String),
    NotAvailable(String),
    InvalidState(String),
    #[zbus(error)]
    ZBus(zbus::Error),
}

fn bus_error(code: &'static str) -> Error {
    match code {
        "busy" => Error::Busy(code.into()),
        "not-configured" | "invalid-config" | "unsupported" => Error::NotConfigured(code.into()),
        _ => Error::NotAvailable(code.into()),
    }
}

struct Control(Engine);

#[zbus::interface(name = "io.github.peedy2495.Viki1.Control")]
impl Control {
    async fn start(&self) -> std::result::Result<String, Error> {
        self.0.start().await.map_err(bus_error)
    }
    async fn toggle(&self) -> std::result::Result<String, Error> {
        let state = self.0.state.lock().await;
        match state.phase {
            "recording" => {
                state.stop.cancel();
                Ok(state.id.clone())
            }
            "idle" | "error" => {
                drop(state);
                self.start().await
            }
            _ => Err(Error::Busy("busy".into())),
        }
    }
    async fn stop(&self) {
        let state = self.0.state.lock().await;
        if state.phase == "recording" {
            state.stop.cancel();
        }
    }
    async fn cancel(&self) {
        self.0.cancel().await;
    }
    async fn preview(&self) -> std::result::Result<OwnedFd, Error> {
        let mut state = self.0.state.lock().await;
        if state.phase != "preview" {
            return Err(Error::InvalidState("no-preview".into()));
        }
        let text = state
            .preview
            .take()
            .ok_or_else(|| Error::InvalidState("no-preview".into()))?;
        let (reader, writer) = std::os::unix::net::UnixStream::pair()
            .map_err(|_| Error::NotAvailable("preview-unavailable".into()))?;
        writer
            .set_nonblocking(true)
            .map_err(|_| Error::NotAvailable("preview-unavailable".into()))?;
        let mut writer = tokio::net::UnixStream::from_std(writer)
            .map_err(|_| Error::NotAvailable("preview-unavailable".into()))?;
        state.cancel.cancel();
        let notification = state.notification;
        *state = State::default();
        drop(state);
        self.0.close_notice(notification).await;
        self.0.emit("idle", "").await;
        tokio::spawn(async move {
            let _ = tokio::time::timeout(Duration::from_secs(5), writer.write_all(text.as_bytes()))
                .await;
        });
        let fd: std::os::fd::OwnedFd = reader.into();
        Ok(fd.into())
    }
    async fn get_status(&self) -> (String, String) {
        let state = self.0.state.lock().await;
        (state.phase.into(), state.id.clone())
    }
    async fn doctor(&self) -> HashMap<String, String> {
        let mut result = viki_core::doctor::probe(Some(&self.0.connection)).await;
        let state = self.0.state.lock().await;
        result.insert("state".into(), state.phase.into());
        result.insert("last-error".into(), state.error.into());
        result.insert(
            "api-config".into(),
            if self.0.provider.is_some() {
                "configured; credentials and live access not tested"
            } else {
                self.0.config_error
            }
            .into(),
        );
        result.insert(
            "mode".into(),
            if self.0.demo {
                "synthetic demo; no microphone/network"
            } else {
                "manual preview; no text injection"
            }
            .into(),
        );
        result
    }
    #[zbus(signal)]
    async fn state_changed(
        emitter: &SignalEmitter<'_>,
        state: &str,
        session_id: &str,
    ) -> zbus::Result<()>;
}

async fn run() -> Result<()> {
    let options = Options::parse();
    let path = options.provider.unwrap_or_else(|| {
        std::env::var_os("XDG_CONFIG_HOME")
            .map(std::path::PathBuf::from)
            .unwrap_or_else(|| {
                std::path::PathBuf::from(std::env::var_os("HOME").unwrap_or_default())
                    .join(".config")
            })
            .join("viki/provider.json")
    });
    let loaded = if options.demo {
        serde_provider_demo()
    } else {
        Provider::load(&path).await.and_then(|provider| {
            if provider.kind == "mock" {
                Err("invalid-config")
            } else {
                Ok(provider)
            }
        })
    };
    let config_error = loaded.as_ref().err().copied().unwrap_or("none");
    if let (Ok(provider), Some(language)) = (&loaded, &options.language) {
        provider::fields(provider, Some(language), &[])?;
    }
    let connection = zbus::Connection::session()
        .await
        .map_err(|_| "session-bus-unavailable")?;
    let engine = Engine {
        state: Arc::new(Mutex::new(State::default())),
        provider: loaded.ok(),
        config_error,
        demo: options.demo,
        language: options.language,
        max_seconds: options.max_seconds,
        connection: connection.clone(),
    };
    connection
        .object_server()
        .at(PATH, Control(engine.clone()))
        .await
        .map_err(|_| "session-bus-unavailable")?;
    connection
        .request_name(BUS)
        .await
        .map_err(|_| "session-bus-unavailable")?;
    eprintln!("vikid: ready");
    let mut terminate = tokio::signal::unix::signal(tokio::signal::unix::SignalKind::terminate())
        .map_err(|_| "signal-unavailable")?;
    tokio::select! { _ = tokio::signal::ctrl_c() => (), _ = terminate.recv() => () }
    engine.cancel().await;
    Ok(())
}

fn serde_provider_demo() -> Result<Provider> {
    // Load through the same parser/validator as real configuration.
    let provider = Provider::demo();
    provider.validate()?;
    Ok(provider)
}

#[tokio::main]
async fn main() {
    if let Err(code) = run().await {
        eprintln!("vikid: {code}");
        std::process::exit(1);
    }
}
