#!/bin/bash
set -eu
uuid=viki-focus@peedy2495.github.io
d=$(mktemp -d)
cleanup() {
    # The private document portal unmounts asynchronously after bus shutdown.
    for _ in {1..50}; do
        if ! mountpoint -q "$d/runtime/doc"; then
            rm -rf --one-file-system -- "$d" && return
        fi
        sleep 0.1
    done
    echo "Temporary GNOME session is still mounted" >&2
    return 1
}
trap cleanup EXIT
export VIKI_WINDOW_TEST=$(realpath "${1:-build/live-test}")
test -x "$VIKI_WINDOW_TEST"
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY SESSION_MANAGER DBUS_SESSION_BUS_ADDRESS
export HOME=$d XDG_CONFIG_HOME=$d/config XDG_DATA_HOME=$d/data XDG_RUNTIME_DIR=$d/runtime XDG_CACHE_HOME=$d/cache XDG_STATE_HOME=$d/state
export GSETTINGS_BACKEND=keyfile XDG_SESSION_TYPE=wayland XDG_CURRENT_DESKTOP=GNOME LIBGL_ALWAYS_SOFTWARE=1 GSK_RENDERER=cairo
mkdir -p "$d/data/gnome-shell/extensions" "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
cp -r "linux/gnome/$uuid" "$d/data/gnome-shell/extensions/"
gsettings set org.gnome.shell welcome-dialog-last-shown-version "99.0" || true
gsettings set org.gnome.shell enabled-extensions "['$uuid']"
timeout -k 3 48 dbus-run-session -- bash -ec '
gnome-shell --wayland --headless --no-x11 --virtual-monitor=1024x768 --wayland-display=viki-screen >"$HOME/shell.log" 2>&1 &
shell=$!
trap "kill $shell 2>/dev/null || true" EXIT
export WAYLAND_DISPLAY=viki-screen
current() { gdbus call --session --dest org.gnome.Shell --object-path /io/github/peedy2495/Viki/Focus --method io.github.peedy2495.Viki.Focus.Current; }
for i in {1..70}; do if current >/dev/null 2>&1; then break; fi; sleep .2; done
current >/dev/null
sleep 6
gdbus call --session --dest org.gnome.Shell --object-path /org/gnome/Shell --method org.freedesktop.DBus.Properties.Set org.gnome.Shell OverviewActive "<false>" || true
sleep 1
zenity --entry --text=synthetic > /dev/null 2>&1 &
one=$!
sleep 2
a=$(current)
echo "Token reply length: ${#a}"
test "${#a}" -gt 35
QT_QPA_PLATFORM=offscreen "$VIKI_WINDOW_TEST" --window-probe > "$HOME/probe.log" &
probe=$!
for i in {1..50}; do grep -q "window pinned" "$HOME/probe.log" && break; sleep 0.1; done
grep -q "window pinned" "$HOME/probe.log"
zenity --entry --text=second > /dev/null 2>&1 &
two=$!
sleep 2
b=$(current)
test "${#b}" -gt 35 && test "$a" != "$b" || exit 1
wait "$probe"
grep -q "window invalidated" "$HOME/probe.log"
kill "$two"
sleep 1
c=$(current)
test "${#c}" -gt 35 && test "$c" != "$b" && test "$c" != "$a" || exit 1
kill "$one"
echo "GNOME window A-B-A passed"
' > "$d/test.log" 2>&1 || { tail -7 "$d/test.log"; tail -10 "$d/shell.log"; exit 1; }
grep 'GNOME window A-B-A passed' "$d/test.log"
