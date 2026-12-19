# Compatibility matrix

Initial baseline: 0.0.1, 2026-12-19. Native CLI/service and demo flow were tested
on a private D-Bus. Automatic desktop insertion is absent, so desktop support
below remains planned. No real microphone/live API test has been executed.

Statuses: **Implemented and tested**, **Implemented, untested**, **Experimental**,
**Planned**, **Unsupported**.

## Linux

| Environment | Session | Status | Outstanding evidence |
| --- | --- | --- | --- |
| KDE Plasma 6 / KWin | Wayland | Planned | Portals, shortcuts, focus identity, Unicode output |
| GNOME / Mutter | Wayland | Planned | Authorized output/shortcut paths, tray alternative |
| Cinnamon | Wayland if available | Planned | Actual session/compositor capability probes |
| Hyprland | Wayland | Planned | Native shortcuts, protocols, reliable target binding |
| Sway | Wayland | Planned | Native shortcuts, layout/protocol availability |
| COSMIC | Wayland | Planned | Portals, protocols, focus/layout information |
| Weston | Wayland | Planned | Input methods, authorized output, hotkeys |
| Other wlroots compositors | Wayland | Planned | Do not assume Sway/Hyprland equivalence |
| X11 sessions | X11 | Planned | XTest, hotkeys, focus, Unicode and XKB |

No row establishes a portal/protocol's presence. Missing focus identity prevents
automatic output. Clipboard is an explicit fallback only. CLI control remains
mandatory without a tray.

## Android

| Android | API | Status | Outstanding evidence |
| --- | --- | --- | --- |
| 9 | 28 | Planned | Minimum: IME, Keystore, audio and dependency compatibility |
| 10 | 29 | Planned | IME, permissions and field switching |
| 11 | 30 | Planned | IME, permissions and field switching |
| 12 / 12L | 31 / 32 | Planned | IME, microphone indication and tablets |
| 13 | 33 | Planned | IME and permissions |
| 14 | 34 | Planned | IME lifecycle and audio |
| 15 | 35 | Planned | IME lifecycle and audio |
| 16 | 36 | Planned | Reverify stable SDK/toolchain combination |
| Newer stable versions | determine in phase 3 | Planned | Official release/API verification |
| 8.1 and earlier | ≤27 | Unsupported | Below the intended minimum |

This is test planning, not compileSdk/targetSdk selection or a claim that Android
16 is the latest stable version. Verify releases at the actual Android build.
Test password protection, offline input and context binding on every supported API.

## Linux foundation evidence

| Area | Status | Evidence/limit |
| --- | --- | --- |
| Rust CLI/service, state changes, demo preview | Implemented and tested | cargo test and private D-Bus smoke; no microphone |
| Provider field allowlist and response normalization | Implemented and tested | Offline unit tests; no actual HTTP upload |
| PipeWire recorder, notifications, Secret Service lookup | Implemented, untested | Reader/WAV checks exist; actual desktop/microphone use remains open |
| Automatic input, focus/layout adapters, portal shortcuts, Qt GUI | Planned | Disabled/not included in initial release |
| DEB/RPM and release files | Implemented and tested | 0.0.1 CI installed packages on Ubuntu 24.04/Fedora 45 and verified checksums |

Unreleased localization changes add English/German catalogs and CLI checks;
those do not establish native Android or desktop-notification rendering support.
