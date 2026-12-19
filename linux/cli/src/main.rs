mod options;
use options::{Action, Options};
use std::collections::BTreeMap;
use tokio::io::{AsyncReadExt, AsyncWriteExt};
use viki_core::i18n::Locale;
use viki_core::{BUS, INTERFACE, PATH};

async fn run(options: Options, locale: Locale) -> Result<(), &'static str> {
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
                diagnostics.insert("daemon".into(), "diag.reachable".into());
            } else {
                diagnostics.insert("daemon".into(), "diag.daemon-unavailable".into());
            }
        }
        for (key, value) in diagnostics {
            println!(
                "{}: {}",
                locale.text(&format!("doctor.{key}")),
                locale.diagnostic(&key, &value)
            );
        }
        return Ok(());
    }
    let proxy = zbus::Proxy::new(&connection, BUS, PATH, INTERFACE)
        .await
        .map_err(|_| "daemon-unavailable")?;
    match options.command {
        Action::Start | Action::Toggle | Action::Dictate => {
            let method = if matches!(options.command, Action::Dictate) {
                "Dictate"
            } else if matches!(options.command, Action::Start) {
                "Start"
            } else {
                "Toggle"
            };
            let id: String = proxy.call(method, &()).await.map_err(bus_error)?;
            println!("{}: {id}", locale.text("cli.session"));
            eprintln!(
                "{}",
                locale.text(if method == "Dictate" {
                    "cli.direct"
                } else {
                    "cli.controls"
                })
            );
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
            println!(
                "{}: {}\n{}: {id}",
                locale.text("cli.state"),
                locale.state(&state),
                locale.text("cli.session")
            );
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
            let mut stdout = tokio::io::stdout();
            stdout
                .write_all(display.as_bytes())
                .await
                .map_err(|_| "preview-unavailable")?;
            stdout
                .write_all(b"\n")
                .await
                .map_err(|_| "preview-unavailable")?;
            stdout.flush().await.map_err(|_| "preview-unavailable")?;
        }
        Action::Doctor => unreachable!(),
    }
    Ok(())
}

fn bus_error(error: zbus::Error) -> &'static str {
    if let zbus::Error::MethodError(name, _, _) = error {
        match name.as_str() {
            "io.github.peedy2495.Viki1.Error.TargetChanged" => "no-target",
            "io.github.peedy2495.Viki1.Error.Busy" => "busy",
            "io.github.peedy2495.Viki1.Error.NotConfigured" => "not-configured",
            "io.github.peedy2495.Viki1.Error.InvalidState" => "no-preview",
            "io.github.peedy2495.Viki1.Error.NotAvailable" => "backend-unavailable",
            _ => "daemon-unavailable",
        }
    } else {
        "daemon-unavailable"
    }
}

#[tokio::main]
async fn main() {
    let locale = Locale::current();
    if let Err(code) = run(Options::localized(locale), locale).await {
        eprintln!("vikictl: {} [{code}]", locale.error(code));
        std::process::exit(1);
    }
}
