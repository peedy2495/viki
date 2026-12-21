Name: viki
Version: %{viki_version}
Release: 1
Summary: Voice-Integrated Keyboard Input for Linux (development preview)
License: MIT
URL: https://github.com/peedy2495/viki
Requires: dbus, pipewire-utils, libsecret, qt6-qtsvg, qt6-qtwebsockets, libxkbcommon, at-spi2-core, qt6-qtwayland, wayland-utils
Recommends: at-spi2-core
AutoReqProv: yes
%global debug_package %{nil}
%global _build_id_links none

%description
Native Qt live dictation, CLI, PipeWire capture and optional virtual keyboard.
No credentials included.

%prep

%build

%install
mkdir -p %{buildroot}
cp -a %{_sourcedir}/stage/. %{buildroot}/

%files
/usr/bin/viki
/usr/share/applications/io.github.peedy2495.Viki.desktop
/usr/share/icons/hicolor/scalable/apps/io.github.peedy2495.Viki.svg
/usr/bin/vikictl
/usr/share/viki
%doc /usr/share/doc/viki
%license /usr/share/licenses/viki

%changelog
* Mon Dec 21 2026 VIKI contributors <noreply@github.com> - 0.0.3-1
- Ship the live desktop app and CLI without a background service.
* Sat Dec 19 2026 VIKI contributors <noreply@github.com> - 0.0.2-1
- Add Qt desktop controls, portal shortcuts and GTK 4 input.
* Sat Dec 19 2026 VIKI contributors <noreply@github.com> - 0.0.1-1
- Initial Linux development release.
