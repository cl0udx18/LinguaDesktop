#!/bin/bash
# Arch Linux x86_64, packaged Telegram dependencies, clean staging directory.
set -euo pipefail
build=$(realpath "$1")
stage=$(realpath "$2")
cd "$(dirname "$(realpath "$0")")"
appsource=$PWD
app="$stage/AppDir"
usr="$app/usr"
bin="$usr/bin"
lib="$usr/lib"
mkdir "$app"
mkdir -p "$bin" "$lib/TelegramDesktop" "$usr/plugins" "$usr/share/licenses"
install -m755 AppRun "$app/"
install -m755 LinguaDesktop "$bin/"
cp -r /usr/lib/{spa-0.2,pipewire-0.3} "$lib/"
cp -r /usr/share/pipewire "$usr/share/"
cp local.lingua.Desktop.desktop "$app/"
cp ../../Telegram/Resources/art/logo_256.png "$app/lingua.png"
cp ../../{LICENSE,LEGAL} "$usr/share/licenses/"
llvm-strip --strip-all -o "$bin/Telegram" "$build/bin/Telegram"
llvm-strip --strip-all -o "$lib/TelegramDesktop/widget" "$build/lib/TelegramDesktop/TelegramWidgetHelper"
install -m755 TelegramWidgetHelper "$lib/TelegramDesktop/"
clang++ -std=c++20 -O2 -s setup.cpp -o "$bin/setup" $(pkg-config --libs --cflags Qt6Widgets)
cp /usr/lib/ld-linux-x86-64.so.2 "$bin/"
cp ../{worker,translate,download_models}.py "$bin/"
cp -a "$stage"/python/cpython-3.12.*-linux-x86_64-gnu "$bin/.venv"
cp -a "$stage"/deps/. "$bin/.venv/lib/python3.12/site-packages/"
rm -rf "$bin/.venv/lib/python3.12/site-packages/bin"
find "$bin/.venv" -name __pycache__ -type d -prune -exec rm -rf '{}' +
printf '[Paths]\nPrefix=..\nPlugins=plugins\n' >"$bin/qt.conf"
plugins=(platforms/libq{xcb,wayland,offscreen}.so imageformats/libq{jpeg,gif,ico,svg,webp}.so
    platforminputcontexts/lib{composeplatforminputcontextplugin,ibusplatforminputcontextplugin}.so)
cd /usr/lib/qt6/plugins
plugins+=(wayland-*/lib*.so xcbglintegrations/*.so tls/*.so iconengines/libqsvgicon.so)
cp --parents "${plugins[@]}" "$usr/plugins/"
ldd "$bin/Telegram" "$bin/setup" "$lib/TelegramDesktop/widget" "${plugins[@]}" > "$stage/dependencies"
if grep 'not found' "$stage/dependencies"; then exit 1; fi
awk '$2 == "=>" && $3 ~ /^\// {print $3}' "$stage/dependencies" | sort -u > "$stage/libraries"
while read -r path; do cp -L "$path" "$lib/"; done < "$stage/libraries"
cp -L /usr/lib/lib{dl,rt,pthread}.so.* "$lib/"
cp -rL /usr/share/licenses/spdx "$usr/share/licenses/"
pacman -Qqo /usr/lib/{spa-0.2,pipewire-0.3} /usr/lib/ld-linux-x86-64.so.2 "${plugins[@]}" $(cat "$stage/libraries") | sort -u > "$stage/owners"
while read -r pkg; do
    if [[ -d /usr/share/licenses/$pkg ]]; then
        cp -rL "/usr/share/licenses/$pkg" "$usr/share/licenses/"
    fi
    read -r name version < <(pacman -Q "$pkg")
    echo "$name $version https://gitlab.archlinux.org/archlinux/packaging/packages/$name/-/tree/$version"
done < "$stage/owners" > "$usr/share/licenses/arch-packages.txt"

# Rust and WebRTC include absolute source paths in diagnostic strings.
# Keep byte offsets stable when normalizing the dedicated build prefix.
python3 - "$bin" "$lib" "$stage" <<'PY'
import mmap, sys
from pathlib import Path
bin, lib, stage = map(Path, sys.argv[1:])
prefix = str(stage.parent).encode()
if len(prefix) < 10 or stage.parent == Path.home():
    raise SystemExit("Use a dedicated build directory")
for file in (bin / "Telegram", lib / "TelegramDesktop/widget"):
    with file.open("r+b") as fp, mmap.mmap(fp.fileno(), 0) as data:
        pos = data.find(prefix + b"/")
        while pos != -1:
            data[pos:pos+len(prefix)] = b"/build/src".ljust(len(prefix), b"_")
            pos = data.find(prefix + b"/", pos + len(prefix))
for file in (bin / ".venv/lib/python3.12").glob("_sysconfigdata*.py"):
    file.write_bytes(file.read_bytes().replace(prefix, b"/build/src"))
PY
mkdir -p "$usr/share/fonts"
cp /usr/share/fonts/TTF/OpenSans-{Regular,Bold,SemiBold,Italic,BoldItalic,SemiBoldItalic}.ttf "$usr/share/fonts/"
cp -r /usr/share/licenses/ttf-opensans "$usr/share/licenses/"
cp "$appsource/fonts.conf" "$usr/share/"
