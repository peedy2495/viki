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
            _ => "diag.unknown",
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
        .unwrap_or("diag.unknown")
        .into(),
    );
    result.insert("compositor".into(), "diag.unknown-compositor".into());
    result.insert("keyboard-layout".into(), "diag.unknown-layout".into());
    result.insert("text-input".into(), "diag.unverified".into());
    result.insert("shortcuts".into(), "diag.shortcuts".into());
    result.insert(
        "audio-command".into(),
        if executable("pw-record") {
            "diag.available"
        } else {
            "diag.missing-audio"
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
            "diag.reachable"
        } else {
            "diag.unverified"
        }
        .into(),
    );
    result.insert("microphone".into(), "diag.microphone".into());
    result.insert("uinput".into(), "diag.no-uinput".into());
    result.insert("wayland-protocols".into(), "diag.protocols".into());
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
                "diag.service-running"
            } else {
                "diag.service-stopped"
            }
            .into(),
        );
    }
    for (key, variable) in [("wayland", "WAYLAND_DISPLAY"), ("x11", "DISPLAY")] {
        result.insert(
            key.into(),
            if env::var_os(variable).is_some_and(|s| !s.is_empty()) {
                "diag.available"
            } else {
                "diag.unverified"
            }
            .into(),
        );
    }
    if std::path::Path::new("/dev/uinput").exists() {
        // Open and immediately close the node without creating a device or emitting input.
        let writable = std::fs::OpenOptions::new()
            .write(true)
            .open("/dev/uinput")
            .is_ok();
        result.insert(
            "uinput".into(),
            if writable {
                "diag.uinput"
            } else {
                "diag.uinput-denied"
            }
            .into(),
        );
    }
    let desktop = env::var("XDG_SESSION_DESKTOP")
        .unwrap_or_default()
        .to_ascii_lowercase();
    let known = [
        "gnome", "plasma", "kde", "cosmic", "cinnamon", "sway", "weston", "hyprland",
    ];
    result.insert(
        "session-desktop".into(),
        known
            .into_iter()
            .find(|x| desktop == *x)
            .unwrap_or("diag.unknown")
            .into(),
    );
    for (bus, compositor) in [
        ("org.kde.KWin", "KWin"),
        ("org.gnome.Mutter.DisplayConfig", "Mutter"),
        ("org.Cinnamon", "Muffin"),
    ] {
        if names.iter().any(|name| name == bus) {
            result.insert("compositor".into(), compositor.into());
            break;
        }
    }
    if let Some(connection) = connection
        && names
            .iter()
            .any(|name| name == "org.freedesktop.portal.Desktop")
    {
        let version = async {
            let proxy = zbus::Proxy::new(
                connection,
                "org.freedesktop.portal.Desktop",
                "/org/freedesktop/portal/desktop",
                "org.freedesktop.portal.GlobalShortcuts",
            )
            .await
            .ok()?;
            proxy.get_property::<u32>("version").await.ok()
        };
        if matches!(
            tokio::time::timeout(Duration::from_secs(1), version).await,
            Ok(Some(1..))
        ) {
            result.insert("shortcuts".into(), "diag.portal-keys".into());
        }
    }
    if env::var_os("WAYLAND_DISPLAY").is_some()
        && let Some(data) = query("wayland-info", &[]).await
    {
        let protocols = [
            "wl_compositor",
            "wl_seat",
            "zwp_text_input_manager_v3",
            "zwp_input_method_manager_v2",
            "zwp_virtual_keyboard_manager_v1",
        ]
        .into_iter()
        .filter(|name| data.contains(&format!("'{name}'")))
        .collect::<Vec<_>>();
        if !protocols.is_empty() {
            result.insert("wayland-protocols".into(), protocols.join(", "));
        }
    }
    if names.iter().any(|name| name == "org.gnome.Shell")
        && let Some(data) = query(
            "gsettings",
            &["get", "org.gnome.desktop.input-sources", "sources"],
        )
        .await
        && let Some(layout) = single_layout(&data)
    {
        result.insert("keyboard-layout".into(), layout.into());
    }
    result
}

fn single_layout(data: &str) -> Option<&str> {
    let name = data
        .trim()
        .strip_prefix("[('xkb', '")?
        .strip_suffix("')]")?;
    (!name.is_empty()
        && name.len() <= 64
        && name
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || b"+_-".contains(&b)))
    .then_some(name)
}

async fn query(program: &str, args: &[&str]) -> Option<String> {
    let mut cmd = Command::new(program);
    cmd.args(args)
        .env("LC_ALL", "C")
        .stdin(Stdio::null())
        .stderr(Stdio::null())
        .kill_on_drop(true);
    let output = tokio::time::timeout(Duration::from_secs(1), cmd.output())
        .await
        .ok()?
        .ok()?;
    output
        .status
        .success()
        .then(|| String::from_utf8_lossy(&output.stdout).into_owned())
}

#[cfg(test)]
mod tests {
    #[test]
    fn ambiguous_layouts_are_not_guessed() {
        assert_eq!(
            super::single_layout("[('xkb', 'de+nodeadkeys')]"),
            Some("de+nodeadkeys")
        );
        assert_eq!(super::single_layout("[('xkb', 'de'), ('xkb', 'us')]"), None);
        assert_eq!(super::single_layout("[('xkb', 'de\n')]"), None);
    }
}
