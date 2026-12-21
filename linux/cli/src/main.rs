mod options;
use options::{Action, Options};
use std::collections::{BTreeMap, HashMap};
use viki_core::i18n::Locale;
use viki_core::{BUS, PATH};

// Resolve the existing owner first. No command may start a desktop process
// or be redirected to a replacement instance during a restart.
async fn desktop(connection: &zbus::Connection) -> zbus::Result<zbus::Proxy<'static>> {
    let bus = zbus::fdo::DBusProxy::new(connection).await?;
    let owner = bus.get_name_owner(BUS.try_into()?).await?;
    zbus::Proxy::new_owned(connection.clone(), owner, PATH, BUS).await
}

async fn run(options: Options, locale: Locale) -> Result<(), &'static str> {
    let connection = zbus::Connection::session().await.ok();
    if matches!(options.command, Action::Doctor) {
        let mut diagnostics: BTreeMap<_, _> = viki_core::doctor::probe(connection.as_ref())
            .await
            .into_iter()
            .collect();
        diagnostics.insert("desktop".into(), "diag.desktop-closed".into());
        if let Some(conn) = &connection
            && let Ok(proxy) = desktop(conn).await
        {
            diagnostics.insert("desktop".into(), "diag.reachable".into());
            let remote: zbus::Result<HashMap<String, String>> = proxy.call("Doctor", &()).await;
            if let Ok(remote) = remote {
                for key in ["state", "api-config", "last-error", "text-input"] {
                    if let Some(value) = remote.get(key) {
                        diagnostics.insert(key.into(), value.clone());
                    }
                }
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
    let connection = connection.ok_or("session-bus-unavailable")?;
    let gui = desktop(&connection)
        .await
        .map_err(|_| "desktop-unavailable")?;
    let action = match options.command {
        Action::Status => {
            let state: String = gui
                .call("Status", &())
                .await
                .map_err(|_| "desktop-unavailable")?;
            println!("{}: {}", locale.text("cli.state"), locale.state(&state));
            return Ok(());
        }
        Action::Show | Action::Quit => {
            let method = if matches!(options.command, Action::Show) {
                "Show"
            } else {
                "Quit"
            };
            return gui
                .call(method, &())
                .await
                .map_err(|_| "desktop-unavailable");
        }
        Action::Start => "start",
        Action::Toggle | Action::Dictate | Action::Live => "toggle",
        Action::Stop => "stop",
        Action::Cancel | Action::LiveCancel => "cancel",
        Action::Doctor => unreachable!(),
    };
    let result: String = gui
        .call("Control", &(action,))
        .await
        .map_err(|_| "desktop-unavailable")?;
    match result.as_str() {
        "ok" => Ok(()),
        "busy" => Err("busy"),
        "idle" => Err("idle"),
        "not-configured" => Err("not-configured"),
        "no-target" => Err("no-target"),
        "commands" => Err("commands"),
        "keyboard" => Err("keyboard"),
        _ => Err("live"),
    }
}

#[tokio::main(flavor = "current_thread")]
async fn main() {
    let locale = Locale::current();
    if let Err(code) = run(Options::localized(locale), locale).await {
        eprintln!("vikictl: {} [{code}]", locale.error(code));
        std::process::exit(1);
    }
}
