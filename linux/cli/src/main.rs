use clap::{Parser, Subcommand};
use std::collections::BTreeMap;
use tokio::io::{AsyncReadExt, AsyncWriteExt};
use viki_core::{BUS, INTERFACE, PATH};

#[derive(Parser)]
#[command(
    version,
    about = "Control VIKI; automatic text injection is disabled in 0.0.1"
)]
struct Options {
    #[command(subcommand)]
    command: Action,
}

#[derive(Subcommand)]
enum Action {
    /// Start an explicitly requested recording (or a configured synthetic demo).
    Start,
    /// Start or stop recording; suitable for a desktop shortcut.
    Toggle,
    /// Stop recording and transcribe; does not type or send text.
    Stop,
    /// Cancel and discard transient audio/preview.
    Cancel,
    /// Display the transient transcript explicitly, then discard the daemon copy.
    Preview,
    /// Display state and session ID, never text or secrets.
    Status,
    /// Probe capabilities without opening the microphone or contacting a provider.
    Doctor,
}

async fn run(options: Options) -> Result<(), &'static str> {
    let connection = zbus::Connection::session()
        .await
        .map_err(|_| "session-bus-unavailable")?;
    if matches!(options.command, Action::Doctor) {
        let mut diagnostics: BTreeMap<_, _> = viki_core::doctor::probe(Some(&connection))
            .await
            .into_iter()
            .collect();
        if let Ok(proxy) = zbus::Proxy::new(&connection, BUS, PATH, INTERFACE).await {
            let remote: zbus::Result<std::collections::HashMap<String, String>> =
                proxy.call("Doctor", &()).await;
            if let Ok(remote) = remote {
                diagnostics.extend(remote);
                diagnostics.insert("daemon".into(), "reachable".into());
            } else {
                diagnostics.insert(
                    "daemon".into(),
                    "unavailable: start vikid or systemctl --user start viki".into(),
                );
            }
        }
        for (key, value) in diagnostics {
            println!("{key}: {value}");
        }
        return Ok(());
    }
    let proxy = zbus::Proxy::new(&connection, BUS, PATH, INTERFACE)
        .await
        .map_err(|_| "daemon-unavailable")?;
    match options.command {
        Action::Start | Action::Toggle => {
            let method = if matches!(options.command, Action::Start) {
                "Start"
            } else {
                "Toggle"
            };
            let id: String = proxy.call(method, &()).await.map_err(bus_error)?;
            println!("session: {id}");
            eprintln!("VIKI: vikictl status / stop / cancel; result: vikictl preview");
        }
        Action::Stop | Action::Cancel => {
            let method = if matches!(options.command, Action::Stop) {
                "Stop"
            } else {
                "Cancel"
            };
            proxy
                .call::<_, _, ()>(method, &())
                .await
                .map_err(bus_error)?;
        }
        Action::Status => {
            let (state, id): (String, String) =
                proxy.call("GetStatus", &()).await.map_err(bus_error)?;
            println!("state: {state}\nsession: {id}");
        }
        Action::Preview => {
            let fd: zbus::zvariant::OwnedFd =
                proxy.call("Preview", &()).await.map_err(bus_error)?;
            let fd: std::os::fd::OwnedFd = fd.into();
            let mut data = Vec::new();
            tokio::fs::File::from_std(std::fs::File::from(fd))
                .take(400001)
                .read_to_end(&mut data)
                .await
                .map_err(|_| "preview-unavailable")?;
            if data.len() > 400000 {
                return Err("invalid-response");
            }
            let text = std::str::from_utf8(&data).map_err(|_| "invalid-response")?;
            let display = viki_core::terminal_preview(text);
            tokio::io::stdout()
                .write_all(display.as_bytes())
                .await
                .map_err(|_| "preview-unavailable")?;
            tokio::io::stdout()
                .write_all(b"\n")
                .await
                .map_err(|_| "preview-unavailable")?;
        }
        Action::Doctor => unreachable!(),
    }
    Ok(())
}

fn bus_error(error: zbus::Error) -> &'static str {
    if let zbus::Error::MethodError(name, _, _) = error {
        match name.as_str() {
            "io.github.peedy2495.Viki1.Error.Busy" => "busy",
            "io.github.peedy2495.Viki1.Error.NotConfigured" => {
                "not-configured: check provider configuration"
            }
            "io.github.peedy2495.Viki1.Error.InvalidState" => "no-preview",
            "io.github.peedy2495.Viki1.Error.NotAvailable" => {
                "backend-unavailable: check vikictl doctor and notification/PipeWire utilities"
            }
            _ => "daemon-unavailable: start vikid or systemctl --user start viki",
        }
    } else {
        "daemon-unavailable"
    }
}

#[tokio::main]
async fn main() {
    if let Err(code) = run(Options::parse()).await {
        eprintln!("vikictl: {code}");
        std::process::exit(1);
    }
}
