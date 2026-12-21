# VIKI – Voice-Integrated Keyboard Input

## Project architecture extension

VIKI is a cross-platform open-source project for Linux and Android.

- Project name: VIKI
- Full name: Voice-Integrated Keyboard Input
- Tagline: Your voice is your keyboard.

Each platform receives an independent native application with consistent
interaction principles, shared technical specifications and a common visual identity.
Repository content uses English; application interfaces are localized. UI language,
keyboard layout and transcription language are independently configurable.
The project is licensed under MIT; see [LICENSE](LICENSE).

## 1. Project structure

Develop the project as a monorepository.

```text
viki/
├── linux/
│   ├── gui/
│   ├── cli/
│   ├── backends/
│   ├── packaging/
│   └── tests/
├── android/
│   ├── app/
│   ├── keyboard/
│   ├── layouts/
│   ├── themes/
│   └── tests/
├── shared/
│   ├── providers/
│   ├── schemas/
│   ├── layouts/
│   ├── vocabulary/
│   ├── profiles/
│   ├── locales/
│   └── testdata/
├── assets/
│   ├── branding/
│   └── icons/
├── docs/
├── scripts/
├── AGENTS.md
├── ARCHITECTURE.md
├── ROADMAP.md
├── SECURITY.md
├── CHANGELOG.md
├── LICENSE
└── README.md
```

Reuse shared components where appropriate. Implement platform-specific behavior
independently.

## 2. Linux application

### Goal

System-wide voice input on Wayland, automatically adapting to the desktop environment.
Wayland is the primary target; X11 is an additional backend.

### Desktop environments

Consider in particular:

- KDE Plasma 6 / KWin
- GNOME / Mutter
- Cinnamon
- Hyprland
- Sway
- COSMIC
- Weston
- Other wlroots-based compositors

Verify the actual interfaces available in each environment and document their limits.

### Automatic environment detection

At startup, determine at least:

- XDG_SESSION_TYPE
- XDG_CURRENT_DESKTOP
- XDG_SESSION_DESKTOP
- WAYLAND_DISPLAY
- DISPLAY
- Available D-Bus services
- Available desktop portals
- Supported Wayland protocols
- Availability of /dev/uinput
- Active keyboard layout
- Available audio backends

Select backends by actual capabilities. Environment variables provide additional
hints only. Manual backend selection must remain possible.

### Modular backends

Provide independent interfaces for:

- GlobalShortcutBackend
- TextInputBackend
- KeyboardLayoutBackend
- WindowFocusBackend
- OverlayBackend
- TrayBackend
- AudioBackend
- NotificationBackend
- SecretStorageBackend

### Global shortcuts

Investigate and support, where the environment permits:

- XDG Desktop Portal GlobalShortcuts
- KDE-specific interfaces
- GNOME-compatible shortcuts
- Compositor-native key bindings
- User-defined desktop shortcuts through vikictl
- X11-compatible hotkeys

Every central function must also be callable from the CLI, including:

```sh
vikictl toggle
vikictl start
vikictl stop
vikictl cancel
vikictl status
vikictl doctor
vikictl show
vikictl quit
```

This allows desktop-configured control when global hotkey support is limited.

### Text input

Investigate these output backends:

- Native Wayland input methods
- Authorized desktop portal interfaces
- Wayland Virtual Keyboard Protocol
- dotool
- Linux uinput
- X11 XTest

Prefer the backend requiring the fewest permissions with the most reliable
Unicode support. Do not request blanket permission to read physical input devices.
The clipboard is allowed only as an explicitly enabled fallback.

### Continuous Linux dictation (Phase 2 design)

Start in **Direct Input** with the floating editor closed. Keep shortcuts
user-configurable. Separate the virtual keyboard output backend from field
classification and from the lifetime of the transcription session. Target
`gpt-live-transcribe` over `wss://api.openai.com/v1/realtime?intent=transcription`.
Keep the session active until stop or cancel, subject to capture limits,
explicit pauses and service failures. Stop finalizes pending speech. Cancel
discards pending output without undoing text already inserted.

Use the current caret for each insertion. In direct mode the destination
application owns the caret. In **Input Field** mode the floating editor owns
its own caret and accepts both ordinary keyboard input and dictation. Apply
edits in arrival order, including selection replacement. Never rewrite a
previous insertion when a late transcript update arrives. Bind pending speech
to a destination generation. Changing targets must never redirect old speech
to the new field. A focus-neutral warning must not move either caret.

Codewords are editable user settings, independent of UI locale and shortcuts.
The default phrases are:

| Action | Spoken alternatives |
| --- | --- |
| Enter key | `Enter` or `Return` |
| Line break (Shift+Enter) | `Zeilenumbruch` |
| Transmit text | `Send Text` |
| Clear | `Delete all` |
| Direct Input | `direct input` |
| Input Field | `input field` |

Interpret commands only from finalized speech, never from physical keystrokes
or provisional transcript updates. Keep the two mode switches distinct from
sending and clearing a draft. Clear empties the active field, including a
supported external editor in Direct Input mode. Transmit text works **only**
in Input Field mode. It transfers the draft to its pinned destination at the
caret. It never submits a message or synthesizes Return. In Direct Input mode
the phrase has no effect. Match every standalone phrase case-insensitively.
The Enter key command presses Enter. Line break presses Shift+Enter. The
receiving application determines the effect of each key. Never map Clear
to a desktop-wide shortcut. If an operation is unavailable, report it.
Execute standalone commands once. Never retry an uncertain insertion.

#### Field warnings

Output starts immediately by default. Each risk category has an independent
warning switch, enabled initially. When enabled, offer warning only, a
configurable countdown in seconds, or pause recording. The countdown controls warning visibility only. Start typing immediately,
even while the warning is visible. Never buffer text or delay output for a
countdown. Only the pause action suspends capture.
Distinguish a known editable object with an unknown type from an ambiguous
focus report. A warning cannot establish a missing destination.

| Field type | Warning | Default action |
| --- | --- | --- |
| Unknown input type | On | Countdown, 3 seconds |
| Terminal | On | Countdown, 3 seconds |
| Ambiguous field | On | Warning only |
| Password or PIN | On | Pause recording and cloud audio |

The warning switch controls presentation independently of mandatory capture
and target protections in SECURITY.md. When several categories match, a
protected field takes precedence. Do not retain audio during a recording pause.

### Keyboard layouts

Detect the active system layout automatically where possible. Support in particular:

- XKB layouts
- Layout variants
- Multiple configured layouts
- Dynamic layout changes
- AltGr
- Dead keys
- Compose sequences
- Unicode characters

Do not hardcode a US keyboard mapping. Unsupported characters require controlled
error handling or preview.

### Desktop integration

The interface should integrate naturally into each desktop. Account for:

- System light/dark settings
- System colors
- Scaling and HiDPI
- Multiple monitors
- Different per-monitor scale factors
- Native notifications
- StatusNotifierItem
- Desktop portals
- Focus-neutral overlays

Provide alternative controls when tray support is unavailable.

### Diagnostics

Implement `vikictl doctor`. Its output should include, for example:

- Operating system
- Desktop environment
- Compositor
- Session type
- Active keyboard layout
- Selected text-input backend
- Selected shortcut backend
- Selected audio backend
- Microphone status
- Portal availability
- Missing permissions
- API configuration status
- Concrete recovery suggestions

Never display API keys or other credentials.

## 3. Android application

### Goal

VIKI for Android is a complete alternative on-screen keyboard with integrated
AI speech recognition. It can be the primary keyboard or coexist with other
installed keyboards. No root access is required. Ordinary input must not depend
on an Accessibility Service.

### Technology

- Kotlin
- Android InputMethodService
- InputConnection
- Jetpack Compose for settings
- Low-latency native rendering and interaction for the keyboard
- Android Keystore
- Android DataStore

Check current stable Android SDK versions and their compatibility.
Intended minimum: Android 9, API 28.

### International layouts

Implement a data-driven layout system. Do not hardcode keyboard mappings in
program logic; define layouts using declarative JSON files.

Initial layouts:

- German – QWERTZ
- Swiss German – QWERTZ
- Austrian German – QWERTZ
- US English – QWERTY
- UK English – QWERTY
- French – AZERTY
- Swiss French
- Spanish – QWERTY
- Italian – QWERTY
- Portuguese
- Dutch
- Polish
- Turkish

Prepare the architecture for:

- Cyrillic layouts
- Greek
- Arabic
- Hebrew
- Right-to-left writing
- Asian input methods with composition and candidate selection

Keyboard layout, UI language and transcription language must be configured independently.

### Keyboard features

- International letter mappings
- Shift
- Caps lock
- Repeating backspace
- Space
- Enter and context-dependent action keys
- Number row
- Numeric keypad
- Symbol layers
- Emoji selection
- Long-press alternatives
- Umlauts and accents
- Cursor control by swiping the spacebar
- Text selection
- Cut, copy and paste
- Undo where supported
- Haptic feedback
- Optional key sound
- Configurable key height
- Configurable keyboard height
- One-handed mode
- Portrait and landscape
- Tablet support

Prepare later versions for:

- Local word suggestions
- Local spelling correction
- User dictionary
- Multilingual prediction
- Swipe typing

### Layout switching

- Globe key to switch enabled layouts
- Optional spacebar swipe
- Long press for layout selection
- Saved preferred layouts
- Custom ordering
- Switching to other installed Android keyboards
- Returning to the previous input method

### Integrated voice input

The microphone key is a central keyboard control and must remain immediately
accessible during ordinary typing.

Modes:

- Tap once to start/stop
- Hold to dictate
- Automatic stop after a configurable silence interval
- Dictation-only mode with minimized keyboard
- Optional preview

During capture, show:

- A visible microphone indicator
- Animated audio level
- Recording time
- Cancel control
- Selected language

After transcription, support:

- Direct insertion through InputConnection.commitText()
- Optional editable preview
- Recording again
- Accepting or discarding
- Optional automatic trailing space

Never automatically submit messages.

### Context-aware keyboards

Use Android EditorInfo and InputType to adapt automatically to:

- Ordinary text fields
- Multiline text
- Email addresses
- URLs
- Phone numbers
- Numeric input
- Decimal numbers
- Search fields
- Password fields

In password fields:

- No voice input
- No cloud processing
- No prediction
- No storage
- No logging
- No learning from input

### Android privacy

Process ordinary typing locally only. Do not automatically transmit entered
text, clipboard content, passwords or surrounding text to an external service.
Only explicitly started voice recordings may be sent to the configured provider.
Ordinary manual typing must remain fully usable without an internet connection.

Protect API keys using Android Keystore-backed encryption. Do not embed shared
API keys in the APK. Request microphone permission only when needed.
If the field or active application changes during transcription, never insert
the result into another field.

## 4. Shared functionality

Both platforms support:

- OpenAI Speech-to-Text
- Configurable transcription providers
- Custom API endpoints
- OpenAI-compatible local servers
- Automatic language detection
- A fixed transcription language
- Custom domain vocabulary
- Text replacements
- Optional text post-processing
- Configurable punctuation
- Configurable recording duration
- Preview before insertion
- Optional cost overview
- Local usage statistics without text content
- Settings export/import without credentials

### Dictation profiles

Implement a shared profile architecture with these presets:

- Standard
- Email
- Messenger
- Programming
- Technical documentation
- Plain text
- Verbatim transcription

Optional AI post-processing is separately enabled and must never allow automatic
execution of dictated instructions.

## 5. Design and branding

VIKI should feel modern, minimal and technically polished. Principles:

- Calm, clear interface
- Clear typography
- Rounded functional controls
- Subtle animation
- Good contrast
- Accessible operation
- Light and dark modes
- System-dependent colors
- Consistent visual identity

Logo concept: combine the letter V, a sound wave and a stylized keyboard key.

## 6. Development priorities

### Phase 1 – Foundations

- Create the monorepository
- Define architecture and interfaces
- Develop shared data formats
- Specify providers
- Establish the test strategy

### Phase 2 – Linux MVP

- Detect Wayland environments
- Capture microphone audio
- Transcribe through OpenAI
- Provide safe virtual text input
- Configurable hotkeys
- CLI controlling one live desktop application over D-Bus, with optional XDG autostart

### Phase 3 – Android MVP

- Native Android keyboard
- German QWERTZ layout
- English QWERTY layout
- Layout switching
- Microphone capture
- OpenAI transcription
- Direct text insertion
- Settings UI

### Phase 4 – Expansion

- More international layouts
- Desktop-specific Linux backends
- Word suggestions
- User dictionary
- Dictation profiles
- Themes
- Extended configuration

### Phase 5 – Publication

- Linux installation packages
- Android APK
- Reproducible builds
- Automated tests
- CI pipelines
- Documentation
- Version management
- Signed releases

Initial Linux packaging and CI have been explicitly brought forward into phase 2.
The initial release version is 0.0.1. Release assets include DEB, RPM, a source
archive and checksum files for every payload.

## 7. Quality requirements

Create a compatibility matrix for all targeted Linux desktops and Android versions.
Distinguish clearly between:

- Implemented and tested
- Implemented, untested
- Experimental
- Planned
- Unsupported

Automated tests use mock providers and synthetic data. Never make paid API calls
without explicit authorization. Document platform limitations. Supply separate
build, test and installation guides for each platform.

## 8. Instructions for Codex

This extension is a binding part of the preceding VIKI specification and takes
precedence where they overlap.

Begin with the shared foundation, then develop the Linux MVP under Wayland first.
Prepare Android project structure and shared interfaces so subsequent extensions
do not require fundamental architecture changes. Work independently toward a
runnable development state, within the explicitly authorized phase and task scope.

Track progress continuously in ROADMAP.md and record completed work in CHANGELOG.md.
