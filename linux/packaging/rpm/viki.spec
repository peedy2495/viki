Name: viki
Version: %{viki_version}
Release: 1
Summary: Voice-Integrated Keyboard Input for Linux (development preview)
License: MIT
URL: https://github.com/peedy2495/viki
Requires: dbus, pipewire-utils, libsecret, qt6-qtsvg, qt6-qtwayland, wayland-utils
AutoReqProv: yes
%global debug_package %{nil}
%global _build_id_links none

%description
Native Qt controls, CLI, PipeWire capture and configurable transcription.
Explicit preview and optional GTK 4 input. No API credentials included.

%prep

%build

%install
mkdir -p %{buildroot}
cp -a %{_sourcedir}/stage/. %{buildroot}/

%files
/usr/bin/viki
/usr/lib64/gtk-4.0/4.0.0/immodules/libim-viki.so
/usr/share/applications/io.github.peedy2495.Viki.desktop
/usr/share/icons/hicolor/scalable/apps/io.github.peedy2495.Viki.svg
/usr/bin/vikid
/usr/bin/vikictl
/usr/lib/systemd/user/viki.service
/usr/share/dbus-1/services/io.github.peedy2495.Viki1.service
/usr/share/viki
%doc /usr/share/doc/viki
%license /usr/share/licenses/viki

%changelog
* Sat Dec 19 2026 VIKI contributors <noreply@github.com> - 0.0.2-1
- Add Qt desktop controls, portal shortcuts and GTK 4 input.
* Sat Dec 19 2026 VIKI contributors <noreply@github.com> - 0.0.1-1
- Initial Linux development release.
