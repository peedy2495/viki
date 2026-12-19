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
cc -Wall -Wextra -Werror -O2 -fPIC -shared linux/input/im-viki.c \
    -o target/release/libim-viki.so $(pkg-config --cflags --libs gtk4)
cc -Wall -Wextra -Werror linux/tests/input.c -o build/input-test $(pkg-config --cflags --libs gtk4)
c++ -std=c++17 -Wall -Wextra -Werror linux/tests/portal.cpp build/qt/moc_portal.o \
    -o build/portal-test $(pkg-config --cflags --libs Qt6DBus)
