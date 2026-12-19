Name: viki
Version: %{viki_version}
Release: 1
Summary: Voice-Integrated Keyboard Input for Linux (development preview)
License: LicenseRef-Not-Declared
URL: https://github.com/peedy2495/viki
Requires: dbus, pipewire-utils, libsecret
AutoReqProv: yes
%global debug_package %{nil}
%global _build_id_links none

%description
Native session service and CLI with bounded PipeWire capture, configurable
transcription and explicit terminal preview. Automatic text injection is
disabled. No API credentials are included. Project license is not yet selected.

%prep

%build

%install
mkdir -p %{buildroot}
cp -a %{_sourcedir}/stage/. %{buildroot}/

%files
/usr/bin/vikid
/usr/bin/vikictl
/usr/lib/systemd/user/viki.service
/usr/share/dbus-1/services/io.github.peedy2495.Viki1.service
/usr/share/viki
%doc /usr/share/doc/viki

%changelog
* Sat Dec 19 2026 VIKI contributors <noreply@github.com> - 0.0.1-1
- Initial Linux development release.
