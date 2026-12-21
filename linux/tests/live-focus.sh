#!/bin/sh
# Use a private accessibility bus and private X display, never the active desktop.
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
unset AT_SPI_BUS_ADDRESS WAYLAND_DISPLAY NO_AT_BRIDGE
export HOME=$d XDG_RUNTIME_DIR=$d XDG_CONFIG_HOME=$d/config XDG_DATA_HOME=$d/data
export VIKI_ISOLATED_FOCUS_TEST=1 QT_ACCESSIBILITY=1 QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1 QT_QPA_PLATFORM=xcb
dbus-run-session -- xvfb-run -a build/live-test --smoke-test --focus
