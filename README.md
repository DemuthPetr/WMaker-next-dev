# <img src="share/neowmaker.svg" style="height: 1.1em; width: 1.1em;" align="top"> NeoWMaker

A Window Maker-style desktop built natively for
[Wayland](https://wayland.freedesktop.org/): a Wayland compositor with the look
and feel of [Window Maker](https://www.windowmaker.org/) and NeXTSTEP, no X
server needed (X11 applications run through XWayland).

Until December 2026 this project was called WMaker-Next. It is unrelated to
[wmaker-next](https://github.com/wmaker-next/wmaker-next), the X11 Window Maker
fork of that name.

NeoWMaker is a fork of [wlmaker](https://github.com/phkaeser/wlmaker)
(WaylandMaker) by Philipp Kaeser, which it builds on and keeps in step with.
Thank you, Philipp! For wlmaker itself, its releases and its documentation,
see [its project page](https://github.com/phkaeser/wlmaker) and
[manual](http://phkaeser.github.io/wlmaker).

Key features:

* Compositor for windows in stacking mode.
* Supports multiple workspaces.
* Appearance inspired by Window Maker, following the look and feel of NeXTSTEP.
* Easy to use, lightweight, low gimmicks and fast.
* Dock and clip, to be extended for dockable apps.

How it looks, running in a window using the default theme:

![Screenshot of NeoWMaker running in a window](doc/neowmaker-default-screenshot.png)

### What NeoWMaker adds

* Minimizing windows to an icon area, as Window Maker's mini-windows.
* Alt+Tab switcher in a stable order, with optional window thumbnails.
* Exposé: all windows side by side, with a search bar. On a key (eg.
  Logo+Tab) or a hot corner; the first window is preselected, a click opens
  the window under it.
* Mini-windows can show a picture of the window, and the icon area can list
  all windows of the workspace, as a taskbar.
* Drag & drop between applications.
* Sleep, restart and shut down from the root menu, besides lock and log out.
* Root menu and window menu stay open after a quick right-click, as in Window
  Maker; or press, drag and release onto an item.
* Panes (dock, clip, icon area, tray) placed at any edge, corner or
  centered, on any screen, above or below the windows; maximized windows keep
  clear of them.
* New windows open on the screen with the pointer; an application reopens
  where its window last closed (`Windows = { RememberPositions = False; }`
  turns that off).
* Window snapping and tiling to halves and quarters; a geometry box while
  moving or resizing.
* Wallpapers per workspace; a primary display; tooltips.
* Saving and restoring the session's applications; a graceful logout that
  lets applications save their state.
* `xdg-activation`, virtual pointer & keyboard, screen capture for
  screenshot tools, better XWayland window positions, fullscreen and maximize
  for X11 applications (eg. VLC), and many fixes.
* A login session with a settings tool and a panel, in [`session/`](session/).

The installed program is `neowmaker`. It reads its configuration from
`~/.config/neowmaker/` (`Config.plist`, `State.plist`, `RootMenu.plist`)
and its data from `${XDG_DATA_DIRS}/neowmaker/`.

### All the details?

wlmaker's manual applies to NeoWMaker too: http://phkaeser.github.io/wlmaker,
for:

* How to configure it (the files are the same, in `~/.config/neowmaker/`).
* Startup options.
* Supported Wayland protocols.

### Build & use it!

* From source: Please follow the [detailed build instructions](doc/BUILD.md)
  for a step-by-step guide.

* Once compiled, see the [these instructions](doc/RUN.md) on how to run
  NeoWMaker in a window or standalone, and to configure it for your needs.

* To log in to NeoWMaker from a login manager, with a settings tool and a
  panel: see [`session/README.md`](session/README.md).

## Contributing

Bug reports for NeoWMaker are welcome in this repository. Changes that
belong to wlmaker itself are best contributed upstream. See
[`CONTRIBUTING.md`](CONTRIBUTING.md) for details, and
[code of conduct](CODE_OF_CONDUCT.md) for more.

## License

Apache 2.0, as wlmaker; see [`LICENSE`](LICENSE) for details.
