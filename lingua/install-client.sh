#!/bin/bash
set -eu
build=$(realpath -- "${1:?Pass the build directory, e.g. out or build}")
cd -- "$(dirname -- "$(realpath -- "$0")")/.."
for dir in "$build/Debug" "$build/Release" "$build/bin" "$build"; do
    [[ -x "$dir/Telegram" && -f "$dir/Telegram" ]] || continue
    for helper in TelegramHelpers/TelegramWidgetHelper ../lib/TelegramDesktop/TelegramWidgetHelper; do
        [[ -x "$dir/$helper" && -f "$dir/$helper" ]] || continue
        install -Dm755 "$dir/$helper" "lingua/$helper"
        install -Dm755 "$dir/Telegram" lingua/Telegram
        echo 'Client installed. Run ./lingua/setup.sh next.'
        exit 0
    done
done
echo 'Could not find Telegram and its widget helper. Check the build directory and build output.' >&2
exit 1
