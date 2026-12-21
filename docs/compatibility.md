# Compatibility matrix

Linux MVP 0.0.3. Automated checks use synthetic data only. The user reported
a successful preview with 0.0.1. No real microphone, external API or interactive
desktop grant was exercised by automated tests.

Statuses: **Implemented and tested**, **Implemented, untested**, **Experimental**,
**Planned**, **Unsupported**.

## Linux

| Environment | Session | Status | Outstanding evidence |
| --- | --- | --- | --- |
| GNOME Shell 51 focus bridge | Private headless Wayland | Experimental | Synthetic A → B → A window changes. Real desktop application behavior unverified. |
| Live desktop | Isolated Linux | Experimental | Synthetic speech segmentation, ordered WebSocket events, Qt caret insertion, protected role and XKB checks. No external API or physical uinput test. |
| CLI dictation | Isolated Linux | Experimental | Prompt, Shell marker handling, literal commands, multi-turn paths, multilingual symbol aliases, prose and Enter reset checked on synthetic text. Live speech accuracy and terminal delivery unverified. |
| Brave and T3 Code | GNOME Wayland | Experimental | Require accessible focus metadata and a compatible output backend. Real field behavior unverified. |
| KDE Plasma 6 / KWin | Wayland | Planned | Portals, shortcuts, focus identity, Unicode output |
| GNOME / Mutter | Wayland | Experimental | GlobalShortcuts v2 interface observed; interactive grant and editor integration untested |
| Cinnamon | Wayland if available | Planned | Actual session/compositor capability probes |
| Hyprland | Wayland | Planned | Native shortcuts, protocols, reliable target binding |
| Sway | Wayland | Planned | Native shortcuts, layout/protocol availability |
| COSMIC | Wayland | Planned | Portals, protocols, focus/layout information |
| X11 sessions | Xvfb | Implemented and tested | Synthetic Qt and AT-SPI focus checks |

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
| Live CLI and GUI | Implemented and tested | Isolated D-Bus lifecycle, idle diagnostics, start rejection, shutdown and unavailable desktop |
| PipeWire and Secret Service | Experimental | Real access requires user testing |
| Live Enter and Shift+Enter | Experimental | Synthetic Qt draft and queued Linux key event checks. External application behavior unverified. |
| Live address formatting | Experimental | Synthetic final transcripts and session configuration tested offline. Recognition accuracy with live audio unverified. |
| Session across focus changes | Experimental | Loopback WebSocket continuity, buffer clear and suppression of stale synthetic completions tested. Live provider and microphone unverified. |
| Qt 6 GUI and portal | Experimental | Offscreen single-page navigation, theme and meter checks, mock recording toggle portal, synthetic Xvfb and headless GNOME 51/XWayland bar clicks with focus retention. Real grants, physical microphone, native Wayland stacking and key storage untested |
| Layout detection | Experimental | Single GNOME XKB parser tested; GDK layout changes require supported runtime and device verification |
| DEB/RPM and release files | Implemented and tested | 0.0.1 CI installed packages on Ubuntu 24.04/Fedora 45 and verified checksums |

The Linux packages include English/German catalogs and CLI checks;
those do not establish native Android or desktop-notification rendering support.
