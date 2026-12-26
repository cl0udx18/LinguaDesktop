#!/bin/bash
set -eu
umask 077
cd -- "$(dirname -- "$(realpath -- "$0")")"
profile="$HOME/.local/share/lingua-desktop"
mkdir -p "$profile"
if [[ ! -x ./Telegram || ! -x .venv/bin/python ]]; then
    echo 'Missing client or translator. See LINGUA.md.' >&2
    exit 1
fi
if [[ -f "$profile/api" ]]; then
    read -r id hash < "$profile/api"
elif [[ ! -t 0 ]] && command -v kdialog >/dev/null; then
    id=$(kdialog --title 'Lingua Desktop · Unofficial client' --inputbox 'Enter your own Telegram API ID from my.telegram.org')
    hash=$(kdialog --title 'Lingua Desktop' --password 'Enter your Telegram API hash. It will be saved in the private Lingua profile.')
else
    echo 'Lingua Desktop is an unofficial client using the Telegram API.'
    echo 'Use your own app credentials from https://my.telegram.org'
    read -rp 'API ID: ' id
    read -rsp 'API hash: ' hash
    echo
fi
if [[ ! $id =~ ^[1-9][0-9]{0,9}$ || $id -gt 2147483647 || ! $hash =~ ^[0-9a-fA-F]{32}$ ]]; then
    if [[ ! -t 0 ]] && command -v kdialog >/dev/null; then
        kdialog --error "Invalid API ID or hash. Check $profile/api"
    else
        echo "Invalid API credentials. Check $profile/api" >&2
    fi
    exit 1
fi
if [[ ! -f "$profile/api" ]]; then
    printf '%s %s\n' "$id" "$hash" > "$profile/api"
fi
exec ./Telegram
