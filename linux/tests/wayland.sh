#!/bin/sh
# A nested compositor supplies a real Wayland seat without touching the host session.
set -eu
export XDG_RUNTIME_DIR="$(mktemp -d)" WAYLAND_DISPLAY=viki-test
export GDK_BACKEND=wayland GTK_IM_MODULE=viki GTK_A11Y=none XDG_SESSION_TYPE=wayland
weston --backend=x11-backend.so --socket="$WAYLAND_DISPLAY" --shell=kiosk-shell.so --use-pixman --no-config >"$XDG_RUNTIME_DIR/log" 2>&1 &
compositor=$!
vikid --demo --max-seconds 20 &
daemon=$!
trap 'kill "$daemon" "$compositor" 2>/dev/null || true; rm -rf "$XDG_RUNTIME_DIR"' EXIT
sleep 1
kill -0 "$compositor" || { cat "$XDG_RUNTIME_DIR/log"; exit 1; }
kill -0 "$daemon"
"$1"
