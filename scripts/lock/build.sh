#!/bin/sh
set -eu
base=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$base/bin"

scanner=${WAYLAND_SCANNER:-wayland-scanner}
proto=/usr/share/wayland-protocols/staging/ext-session-lock/ext-session-lock-v1.xml
"$scanner" client-header "$proto" "$base/bin/ext-session-lock-v1.h"
"$scanner" private-code "$proto" "$base/bin/ext-session-lock-v1.c"

output=$(mktemp "$base/bin/.lock.XXXXXX")
trap 'rm -f "$output"' 0 HUP INT TERM

cc_bin=${CC:-cc}
packages="wayland-client pangocairo"
if pkg-config --exists xkbcommon; then
    packages="$packages xkbcommon"
    extra_libs=
else
    xkb_lib=$("$cc_bin" -print-file-name=libxkbcommon.so.0)
    extra_libs=$xkb_lib
fi

if [ -r /usr/include/security/pam_appl.h ]; then
    pam_lib=-lpam
else
    pam_lib=$("$cc_bin" -print-file-name=libpam.so.0)
fi

cflags=$(pkg-config --cflags $packages)
libs=$(pkg-config --libs $packages)

"$cc_bin" -std=gnu11 -O2 -Wall -Wextra -fstack-protector-strong \
    $cflags \
    -I"$base/bin" "$base/lock.c" "$base/bin/ext-session-lock-v1.c" \
    -o "$output" $libs $extra_libs $pam_lib -lm
chmod 755 "$output"
mv "$output" "$base/bin/lock"
