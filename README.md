# WMaker-Next session

Login session and tools for [WMaker-Next](https://github.com/DemuthPetr/WMaker-next) (a fork of [wlmaker](https://github.com/phkaeser/wlmaker)),
a Window Maker-style Wayland compositor, on Arch Linux with Plasma Login Manager / SDDM.

| File | What |
|---|---|
| `wmaker-next-session` | Session entry point: Wayland environment, starts `wmaker-next` with XWayland. |
| `wmaker-next-autostart` | Run by the compositor's `Autostart`: exports the session to D-Bus/systemd, then starts XDG autostart entries with `dex`. |
| `wmaker-next-settings` | PyQt6 preferences in the style of Window Maker's WPrefs: dock (launchers incl. import from the Plasma panel, lines, snake order, sorting, icon size), panel bar and notifications, window effects, Alt+Tab switcher, autostart apps, generated root menu. `--import-plasma-dock` and `--generate-menu` run headless. |
| `wmaker-next.desktop` | Login screen entry ("WMaker-Next"), for `/usr/share/wayland-sessions/`. |
| `wmaker-next-settings.desktop` | Menu entry for the settings tool. |
| `icons/` | The settings tool's icon (SVG, and PNGs for the dock). |
| `panel/` | `wmaker-next-panel` (C++/Qt6, layer-shell): clock bar and the desktop notification server. Config: `~/.config/wmaker-next/panel.ini`. |

## Install

Build the panel: `cmake -S panel -B panel/build -DCMAKE_INSTALL_PREFIX=$HOME/.local && cmake --build panel/build && cmake --install panel/build`.


```bash
install -m755 wmaker-next-session wmaker-next-autostart wmaker-next-settings ~/.local/bin/
install -Dm644 wmaker-next-settings.desktop ~/.local/share/applications/wmaker-next-settings.desktop
install -Dm644 icons/wmaker-next-settings.svg ~/.local/share/icons/hicolor/scalable/apps/wmaker-next-settings.svg
for s in 48 64 128; do install -Dm644 icons/wmaker-next-settings-$s.png ~/.local/share/icons/hicolor/${s}x${s}/apps/wmaker-next-settings.png; done
sudo install -Dm644 wmaker-next.desktop /usr/share/wayland-sessions/wmaker-next.desktop
```

Needs `dex`, `foot`, `fuzzel`, `swaylock`, `brightnessctl` and `python-pyqt6`. The compositor, `wmaker-next`, is built
from the fork's `minimize` branch and installed to `~/.local`; its configuration is in
`~/.config/wmaker-next/`.
