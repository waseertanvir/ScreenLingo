#!/usr/bin/env bash
# Installs and enables the ScreenLingo GNOME Shell extension for the current user.
# GNOME on Wayland only loads newly installed extensions after logging out and in.
set -euo pipefail

uuid=screenlingo@waseertanvir.github.io
source_dir="$(cd "$(dirname "$0")/.." && pwd)/extras/gnome-shell-extension/$uuid"
target_dir="${XDG_DATA_HOME:-$HOME/.local/share}/gnome-shell/extensions/$uuid"

mkdir -p "$target_dir"
cp "$source_dir/metadata.json" "$source_dir/extension.js" "$target_dir/"
echo "installed into $target_dir"

if gnome-extensions enable "$uuid" 2>/dev/null; then
    echo "enabled"
else
    echo "GNOME Shell has not picked it up yet: log out and back in, then run"
    echo "  gnome-extensions enable $uuid"
fi
