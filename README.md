# WMaker-next-session

Login session and tools for [WMaker-next](https://github.com/DemuthPetr/WMaker-next) (a fork of [wlmaker](https://github.com/phkaeser/wlmaker)),
a Window Maker-style Wayland compositor, on Arch Linux with Plasma Login Manager / SDDM.

| File | What |
|---|---|
| `wlmaker-session` | Session entry point: Wayland environment, starts wlmaker with XWayland. |
| `wlmaker-autostart` | Run by wlmaker's `Autostart`: exports the session to D-Bus/systemd, then starts XDG autostart entries with `dex`. |
| `wlmaker-settings` | PyQt6 tool: dock launchers (incl. import from the Plasma panel), autostart apps, generated root menu. `--import-plasma-dock` and `--generate-menu` run headless. |
| `wlmaker.desktop` | Login screen entry, for `/usr/share/wayland-sessions/`. |
| `wlmaker-settings.desktop` | Menu entry for the settings tool. |

## Install

```bash
install -m755 wlmaker-session wlmaker-autostart wlmaker-settings ~/.local/bin/
install -Dm644 wlmaker-settings.desktop ~/.local/share/applications/wlmaker-settings.desktop
sudo install -Dm644 wlmaker.desktop /usr/share/wayland-sessions/wlmaker.desktop
```

Needs `dex`, `foot`, `fuzzel`, `swaylock`, `brightnessctl` and `python-pyqt6`. wlmaker itself is built from
the fork's `minimize` branch and installed to `~/.local`.
