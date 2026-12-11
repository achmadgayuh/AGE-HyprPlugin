# AGE-Corners

A Hyprland window decoration plugin that draws targeting-reticle corner brackets outside window borders, complete with spawn/focus flash animations, soft glow, and optional connecting lines.

## Installation

### Via `hyprpm` (Recommended)
```bash
hyprpm update
hyprpm add https://github.com
hyprpm enable AGE-Corners
hyprpm reload
```

### Manual Build
```bash
make -C AGE-Corners all
hyprctl plugin load "\$PWD/AGE-Corners/AGE-Corners.so"
```

## Configuration

Configure the plugin under the `plugin:age_corners` namespace (e.g., via `hl.config` in Lua or standard Hyprland config):

* **General:** `enabled` (`1`), `offset` (`10`), `length` (`100`), `thickness` (`2`)
* **Colors:** `col.active` (`0`), `col.inactive` (`0`) *(set `0` to follow Hyprland's default border colors)*
* **Flash Effects:** `flash_count` (`3`), `flash_duration` (`150`), `flash_on_focus` (`0`), `focus_flash_count` (`3`), `focus_flash_duration` (`150`)
* **Glow & Frame Lines:** `glow` (`0`), `glow.size` (`12`), `glow.strength` (`0.5`), `col.glow` (`0`), `lines` (`0`), `lines.thickness` (`1`), `lines.offset`, `col.lines` (`0`)
