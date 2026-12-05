#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
rev=c3fcafdc10146beb5919319d0683e44e3c30d537
mh="build/minhook-$rev"
if [ ! -d "$mh" ]; then
    curl -fsSL "https://codeload.github.com/TsudaKageyu/minhook/tar.gz/$rev" -o build/minhook.tar.gz
    tar -xzf build/minhook.tar.gz -C build
fi
"${ZIG:-zig}" cc -target x86_64-windows-gnu -O2 -shared -I"$mh/include" mod.c \
    "$mh/src/buffer.c" "$mh/src/hook.c" "$mh/src/trampoline.c" "$mh/src/hde/hde64.c" \
    -o build/KeepRetreatRewards.asi
cp "$mh/LICENSE.txt" build/MinHook-LICENSE.txt
