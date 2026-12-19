use std::{collections::HashMap, env, process::Stdio, time::Duration};
use tokio::process::Command;

pub fn executable(name: &str) -> bool {
    use std::os::unix::fs::PermissionsExt;
    env::var_os("PATH").is_some_and(|path| {
        env::split_paths(&path).any(|directory| {
            std::fs::metadata(directory.join(name))
                .is_ok_and(|meta| meta.is_file() && meta.permissions().mode() & 0o111 != 0)
        })
    })
}

pub async fn probe(connection: Option<&zbus::Connection>) -> HashMap<String, String> {
    let mut result = HashMap::new();
    result.insert("version".into(), env!("CARGO_PKG_VERSION").into());
    result.insert("os".into(), "linux".into());
    result.insert(
        "session".into(),
        match env::var("XDG_SESSION_TYPE").as_deref() {
            Ok("wayland") => "wayland",
            Ok("x11") => "x11",
            _ => "unknown",
        }
        .into(),
    );
    let desktop = env::var("XDG_CURRENT_DESKTOP")
        .unwrap_or_default()
        .to_ascii_lowercase();
    result.insert(
        "desktop-hint".into(),
        [
            "kde", "gnome", "cinnamon", "hyprland", "sway", "cosmic", "weston",
        ]
        .into_iter()
        .find(|name| desktop.split(':').any(|part| part == *name))
        .unwrap_or("unknown")
        .into(),
    );
    result.insert(
        "compositor".into(),
        "unknown: protocol probes pending".into(),
    );
    result.insert(
        "keyboard-layout".into(),
        "unknown: no layout backend enabled".into(),
    );
    result.insert(
        "text-input".into(),
        "disabled: reliable target identity unavailable; manual preview only".into(),
    );
    result.insert(
        "shortcuts".into(),
        "desktop configuration: bind vikictl toggle/cancel".into(),
    );
    result.insert(
        "audio-command".into(),
        if executable("pw-record") {
            "available"
        } else {
            "missing: install PipeWire utilities"
        }
        .into(),
    );
    let audio = if executable("pw-cli") {
        let mut command = Command::new("pw-cli");
        command
            .args(["info", "0"])
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(Stdio::null())
            .kill_on_drop(true);
        tokio::time::timeout(Duration::from_secs(2), command.status())
            .await
            .is_ok_and(|status| status.is_ok_and(|status| status.success()))
    } else {
        false
    };
    result.insert(
        "pipewire".into(),
        if audio {
            "reachable"
        } else {
            "unavailable or not verified"
        }
        .into(),
    );
    result.insert(
        "microphone".into(),
        "not opened: verify permission with an explicit recording".into(),
    );
    result.insert("uinput".into(), "not requested: disabled backend".into());
    result.insert(
        "wayland-protocols".into(),
        "not probed; no support inferred from environment".into(),
    );
    let names: Vec<String> = if let Some(connection) = connection {
        let query = async {
            let proxy = zbus::Proxy::new(
                connection,
                "org.freedesktop.DBus",
                "/org/freedesktop/DBus",
                "org.freedesktop.DBus",
            )
            .await
            .ok()?;
            proxy.call("ListNames", &()).await.ok()
        };
        tokio::time::timeout(Duration::from_secs(2), query)
            .await
            .ok()
            .flatten()
            .unwrap_or_default()
    } else {
        Vec::new()
    };
    for (key, name) in [
        ("portal", "org.freedesktop.portal.Desktop"),
        ("secret-service", "org.freedesktop.secrets"),
        ("notifications", "org.freedesktop.Notifications"),
    ] {
        result.insert(
            key.into(),
            if names.iter().any(|entry| entry == name) {
                "running; capabilities not verified"
            } else {
                "not running; activation may be possible"
            }
            .into(),
        );
    }
    result
}
