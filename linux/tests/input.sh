#!/bin/sh
set -eu
export GTK_IM_MODULE=viki GTK_A11Y=none GDK_BACKEND=x11
vikid --demo --max-seconds 20 &
daemon=$!
trap 'kill "$daemon" 2>/dev/null || true' EXIT
sleep 0.3
kill -0 "$daemon"
xvfb-run -a "$1"
