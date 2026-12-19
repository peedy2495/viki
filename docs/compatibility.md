# Compatibility matrix

Linux MVP 0.0.2. Automated checks use synthetic data only. The user reported
a successful preview with 0.0.1. No real microphone, external API or interactive
desktop grant was exercised by automated tests.

Statuses: **Implemented and tested**, **Implemented, untested**, **Experimental**,
**Planned**, **Unsupported**.

## Linux

| Environment | Session | Status | Outstanding evidence |
| --- | --- | --- | --- |
| KDE Plasma 6 / KWin | Wayland | Planned | Portals, shortcuts, focus identity, Unicode output |
| GNOME / Mutter | Wayland | Experimental | GlobalShortcuts v2 interface observed; interactive grant and editor integration untested |
| Cinnamon | Wayland if available | Planned | Actual session/compositor capability probes |
| Hyprland | Wayland | Planned | Native shortcuts, protocols, reliable target binding |
| Sway | Wayland | Planned | Native shortcuts, layout/protocol availability |
| COSMIC | Wayland | Planned | Portals, protocols, focus/layout information |
| Weston | Wayland | Implemented and tested | Nested Weston 13, GTK 4 text and text view, focus change, password rejection; no portal grant |
| Other wlroots compositors | Wayland | Planned | Do not assume Sway/Hyprland equivalence |
| X11 sessions | X11 | Implemented and tested | Xvfb GTK 4 tests only; no XTest or real desktop claim |

Probe the current session independently. Missing focus identity prevents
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
| Provider field allowlist and response normalization | Implemented and tested | Synthetic loopback multipart, redirect rejection, HTTP failures; no live API |
| PipeWire recorder, notifications, Secret Service lookup | Implemented, untested | Reader/WAV checks exist; actual desktop/microphone use remains open |
| GTK 4 Unicode input and focus | Implemented and tested | Xvfb and nested Weston, synthetic GtkText and GtkTextView |
| Qt 6 GUI and portal | Experimental | Offscreen startup and mock portal registration/activation; real grants, tray and key storage untested |
| Layout detection | Experimental | Single GNOME XKB parser tested; GDK layout changes require supported runtime and device verification |
| DEB/RPM and release files | Implemented and tested | 0.0.1 CI installed packages on Ubuntu 24.04/Fedora 45 and verified checksums |

The Linux packages include English/German catalogs and CLI checks;
those do not establish native Android or desktop-notification rendering support.
