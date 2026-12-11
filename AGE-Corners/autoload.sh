#!/usr/bin/env bash
# Startup fallback: ensure AGE-Corners is loaded and its settings applied.
# Run from hyprland.lua on hyprland.start; safe to run repeatedly.
set -euo pipefail

sleep 2

DIR="$(cd "$(dirname "$0")" && pwd)"

if ! hyprctl plugin list | grep -q "AGE-Corners"; then
    hyprctl plugin load "$DIR/AGE-Corners.so"
fi

# re-apply plugin settings if they live in a Lua module (guarded by pcall
# inside plugins.lua) — adapt the path to your own config layout
PLUGCONF="$HOME/.config/hypr/config/plugins.lua"
[ -f "$PLUGCONF" ] && hyprctl eval 'dofile(os.getenv("HOME") .. "/.config/hypr/config/plugins.lua")'
