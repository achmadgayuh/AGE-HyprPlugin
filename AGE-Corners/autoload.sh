#!/usr/bin/env bash
# AGE-Corners Autoload Fallback
# Ensures the AGE-Corners plugin is loaded and its configuration is applied.
# Safe to run repeatedly on Hyprland startup.

set -euo pipefail

# ── CONFIGURATION ──────────────────────────────────────────────

PLUGIN_NAME="AGE-Corners"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PLUGIN_SO="$SCRIPT_DIR/${PLUGIN_NAME}.so"
LUA_CONF="$HOME/.config/hypr/config/plugins.lua"
STARTUP_DELAY=2

# ── PLUGIN LOADER ──────────────────────────────────────────────

sleep "$STARTUP_DELAY"

# Load the compiled plugin binary if it is not already active.
if ! hyprctl plugin list | grep -Fq "$PLUGIN_NAME"; then
    if [ -f "$PLUGIN_SO" ]; then
        hyprctl plugin load "$PLUGIN_SO"
    else
        printf 'Error: %s not found\n' "$PLUGIN_SO" >&2
        exit 1
    fi
fi

# ── CONFIGURATION SYNC ─────────────────────────────────────────

# Re-apply plugin settings if the external Lua configuration exists.
if [ -f "$LUA_CONF" ]; then
    hyprctl eval "dofile('$LUA_CONF')"
fi
