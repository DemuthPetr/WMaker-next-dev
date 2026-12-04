# WMaker-Next session

Login session and tools for WMaker-Next, the compositor in this repository (a fork of
[wlmaker](https://github.com/phkaeser/wlmaker)). Made for Arch Linux with Plasma Login Manager / SDDM.
Until December 2026 this was the separate repository WMaker-next-session; its history is kept here.

| File | What |
|---|---|
| `wmaker-next-session` | Session entry point: Wayland environment, starts `wmaker-next` with XWayland. |
| `wmaker-next-autostart` | Run by the compositor's `Autostart`: exports the session to D-Bus/systemd, then starts XDG autostart entries with `dex`. |
| `wmaker-next-settings` | PyQt6 preferences in the style of Window Maker's WPrefs: dock (launchers incl. import from the Plasma panel, lines, snake order, sorting, icon size), panes (placement; mini-windows with thumbnails or all windows as a taskbar), panel bar and notifications, window effects, Alt+Tab switcher and Exposé, hot corners, autostart apps, generated root menu with a Session submenu (lock, log out, sleep, restart, shut down). `--import-plasma-dock` and `--generate-menu` run headless. |
| `wmaker-next.desktop` | Login screen entry ("WMaker-Next"), for `/usr/share/wayland-sessions/`. |
| `wmaker-next-settings.desktop` | Menu entry for the settings tool. |
| `icons/` | The settings tool's icon (SVG, and PNGs for the dock). |
| `panel/` | `wmaker-next-panel` (C++/Qt6, layer-shell): clock bar, tray and the desktop notification server. Config: `~/.config/wmaker-next/panel.ini`. Also builds `wmaker-next-screenshot` and `wmaker-next-outputs`. |

## Install

First build and install the compositor to `~/.local`, from the repository root (see [`doc/BUILD.md`](../doc/BUILD.md)).
Then, in this directory, build the panel: `cmake -S panel -B panel/build -DCMAKE_INSTALL_PREFIX=$HOME/.local && cmake --build panel/build && cmake --install panel/build`.


```bash
install -m755 wmaker-next-session wmaker-next-autostart wmaker-next-settings ~/.local/bin/
install -Dm644 wmaker-next-settings.desktop ~/.local/share/applications/wmaker-next-settings.desktop
install -Dm644 icons/wmaker-next-settings.svg ~/.local/share/icons/hicolor/scalable/apps/wmaker-next-settings.svg
for s in 48 64 128; do install -Dm644 icons/wmaker-next-settings-$s.png ~/.local/share/icons/hicolor/${s}x${s}/apps/wmaker-next-settings.png; done
sed "s|^Exec=.*|Exec=$HOME/.local/bin/wmaker-next-session|" wmaker-next.desktop | sudo tee /usr/share/wayland-sessions/wmaker-next.desktop >/dev/null
```

The login manager does not search `~/.local/bin`, so the session entry gets the full path.

Needs `dex`, `foot`, `fuzzel`, `swaylock`, `brightnessctl` and `python-pyqt6`. The compositor's configuration is in
`~/.config/wmaker-next/`.
