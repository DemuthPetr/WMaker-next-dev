# WMaker-next-session

Login session and tools for [WMaker-next](https://github.com/DemuthPetr/WMaker-next) (a fork of [wlmaker](https://github.com/phkaeser/wlmaker)),
a Window Maker-style Wayland compositor, on Arch Linux with Plasma Login Manager / SDDM.

| File | What |
|---|---|
| `wlmaker-session` | Session entry point: Wayland environment, starts wlmaker with XWayland. |
| `wlmaker-autostart` | Run by wlmaker's `Autostart`: exports the session to D-Bus/systemd, then starts XDG autostart entries with `dex`. |
| `wmaker-next-settings` | PyQt6 preferences in the style of Window Maker's WPrefs: dock (launchers incl. import from the Plasma panel, lines, snake order, sorting, icon size), panel bar and notifications, window effects, Alt+Tab switcher, autostart apps, generated root menu. `--import-plasma-dock` and `--generate-menu` run headless. |
| `wlmaker.desktop` | Login screen entry, for `/usr/share/wayland-sessions/`. |
| `wmaker-next-settings.desktop` | Menu entry for the settings tool. |
| `icons/` | The settings tool's icon (SVG, and PNGs for the dock). |
| `panel/` | `wmaker-next-panel` (C++/Qt6, layer-shell): clock bar and the desktop notification server. Config: `~/.config/wmaker-next/panel.ini`. |

## Install

Build the panel: `cmake -S panel -B panel/build -DCMAKE_INSTALL_PREFIX=$HOME/.local && cmake --build panel/build && cmake --install panel/build`.


```bash
install -m755 wlmaker-session wlmaker-autostart wmaker-next-settings ~/.local/bin/
install -Dm644 wmaker-next-settings.desktop ~/.local/share/applications/wmaker-next-settings.desktop
install -Dm644 icons/wmaker-next-settings.svg ~/.local/share/icons/hicolor/scalable/apps/wmaker-next-settings.svg
for s in 48 64 128; do install -Dm644 icons/wmaker-next-settings-$s.png ~/.local/share/icons/hicolor/${s}x${s}/apps/wmaker-next-settings.png; done
sudo install -Dm644 wlmaker.desktop /usr/share/wayland-sessions/wlmaker.desktop
```

Needs `dex`, `foot`, `fuzzel`, `swaylock`, `brightnessctl` and `python-pyqt6`. wlmaker itself is built from
the fork's `minimize` branch and installed to `~/.local`.
