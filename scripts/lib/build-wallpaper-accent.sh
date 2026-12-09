#!/bin/sh
set -eu
base=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$base/bin"
output=$(mktemp "$base/bin/.wallpaper-accent.XXXXXX")
trap 'rm -f "$output"' 0 HUP INT TERM
cflags=$(pkg-config --cflags gdk-pixbuf-2.0)
libs=$(pkg-config --libs gdk-pixbuf-2.0)
${CC:-cc} -std=gnu11 -O2 -Wall -Wextra -fstack-protector-strong \
    $cflags "$base/wallpaper-accent.c" -o "$output" $libs -lm
chmod 755 "$output"
mv "$output" "$base/bin/wallpaper-accent"
