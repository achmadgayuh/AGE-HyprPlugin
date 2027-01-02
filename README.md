# AGE-HyprPlugin

A collection of custom Hyprland plugins by Achmad Gayuh.

## Plugins

### `AGE-Corners`
A window decoration plugin that draws targeting-reticle corner brackets outside window borders—complete with spawn/focus flash animations, stepped soft glow, and optional connecting edge lines.


## Installation

### Via `hyprpm` (Recommended)
```bash
hyprpm update
hyprpm add https://github.com/achmadgayuh/AGE-HyprPlugin
hyprpm enable AGE-Corners
hyprpm reload
```
### Manual Build
Requires Hyprland headers (`hyprland`), `pixman-1`, `libdrm`, and a C++26-compatible compiler (`g++`):
```bash
git clone https://github.com AGE-HyprPlugin
make -C AGE-Corners all
hyprctl plugin load "$PWD/AGE-Corners/AGE-Corners.so"
```
To compile with debug symbols (`-g`):
```bash
make -C AGE-Corners debug
```

### Uninstallation

If installed via `hyprpm`:
```bash
hyprpm disable AGE-Corners
hyprpm remove https://github.com/achmadgayuh/AGE-HyprPlugin
hyprpm reload
```

If loaded manually:
```bash
hyprctl plugin unload "$PWD/AGE-Corners/AGE-Corners.so"
```


## Configuration

Configure the plugin under the `plugin:age_corners` namespace.

### Standard Hyprland Config (`hyprland.conf`)
```ini
plugin {
    age_corners {
        enabled        = 1
        offset         = 10
        length         = 100
        thickness      = 2
        col.active     = 0
        col.inactive   = 0
        flash_count    = 3
        flash_duration = 150
    }
}
```

### Lua Config (`hyprland.lua`)

If installed via `hyprpm` (ensure `hyprpm reload` runs first):
```lua
hl.config({
    plugin = {
        ["age_corners"] = {
            offset           = 10,
            length           = 100,
            thickness        = 2,
            ["col.active"]   = 0,
            ["col.inactive"] = 0,
        },
    },
})
```

If built manually from source, load the `.so` binary directly before calling `hl.config`:
```lua
local cornersSo = "/path/to/AGE-HyprPlugin/AGE-Corners/AGE-Corners.so"
local f = io.open(cornersSo, "r")
if f then
    f:close()
    hl.plugin.load(cornersSo)
    hl.config({
        plugin = {
            ["age_corners"] = {
                offset           = 10,
                length           = 100,
                thickness        = 2,
                ["col.active"]   = 0,
                ["col.inactive"] = 0,
            },
        },
    })
end
```


## Options Reference

### Core & Colors

| Option | Type | Default | Description |
| :--- | :---: | :---: | :--- |
| `enabled` | `int` | `1` | Toggle brackets and reserved margin (`0` = off, `1` = on). |
| `offset` | `int` | `10` | Gap in pixels between the window border and corner brackets. |
| `length` | `int` | `100` | Length in pixels of each bracket arm. |
| `thickness` | `int` | `2` | Thickness in pixels of the bracket lines. |
| `col.active` | `color` | `0` | Bracket color on the active window (`0` = follow `general:col.active_border`). |
| `col.inactive` | `color` | `0` | Bracket color on inactive windows (`0` = follow `col.active` or `general:col.inactive_border`). |

### Flash Animations

| Option | Type | Default | Description |
| :--- | :---: | :---: | :--- |
| `flash_count` | `int` | `3` | Number of on/off pulses when a window spawns (`0` = disabled). |
| `flash_duration` | `int` | `150` | Duration in milliseconds per spawn flash phase (min `16`). |
| `flash_on_focus` | `int` | `0` | Flash brackets when a window gains focus (`0` = off, `1` = on). |
| `focus_flash_count` | `int` | `3` | Number of on/off pulses when focusing a window (`0` = disabled). |
| `focus_flash_duration` | `int` | `150` | Duration in milliseconds per focus flash phase (min `16`). |

### Glow & Connecting Lines

| Option | Type | Default | Description |
| :--- | :---: | :---: | :--- |
| `glow` | `int` | `0` | Draw a layered glow behind brackets during active flash bursts (`0` = off, `1` = on). |
| `glow.size` | `int` | `12` | Glow spread distance in pixels. |
| `glow.strength` | `float` | `0.5` | Overall glow intensity (`0.0` to `1.0`). |
| `col.glow` | `color` | `0` | Glow color (`0` = follow the bracket's own color). |
| `lines` | `int` | `0` | Draw connecting lines between bracket tips along each edge (`0` = off, `1` = on). |
| `lines.thickness` | `int` | `1` | Thickness in pixels of the connecting lines. |
| `lines.offset` | `int` | `0` | Inward shift in pixels for connecting lines (negative = outward). |
| `col.lines` | `color` | `0` | Connecting line color (`0` = follow the bracket's own color). |

## License

This project is licensed under the [BSD 3-Clause License](LICENSE).
