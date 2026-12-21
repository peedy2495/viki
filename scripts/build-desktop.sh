#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/qt target/release
(
    cd build/qt
    qmake6 ../../linux/gui/viki.pro
    make -j2
)
cp build/qt/viki target/release/
c++ -std=c++17 -Wall -Wextra -Werror linux/tests/portal.cpp build/qt/moc_portal.o \
    -o build/portal-test $(pkg-config --cflags --libs Qt6DBus)
c++ -std=c++17 -Wall -Wextra -Werror -fPIC linux/tests/live.cpp \
    build/qt/moc_keyboard.o build/qt/moc_target.o build/qt/moc_live.o build/qt/moc_stream.o build/qt/qrc_resources.o \
    -o build/live-test $(pkg-config --cflags --libs Qt6Widgets Qt6WebSockets Qt6DBus atspi-2 gobject-2.0 xkbcommon)
