# Hide Cursor — Xfce panel plugin

A button for the Xfce panel that hides or shows the mouse cursor with a click,
a tap on the touchscreen or a keyboard shortcut. Designed for convertible
laptops (Lenovo ThinkPad Yoga, HP Spectre x360, Dell XPS 13 2-in-1 and the
like) when used in touch mode.

- Works in **X11** sessions (it uses the XFixes extension, like
  `unclutter-xfixes`).
- The cursor stays hidden across the whole screen, even if you move the mouse
  or touch the screen, until you show it again.
- If the panel restarts or crashes, the cursor comes back by itself: it can't
  get "lost".
- The cursor is always visible when you log in.

The interface is available in English and Spanish.

## Requirements

On Debian, Ubuntu and derivatives:

```sh
sudo apt install build-essential meson ninja-build gettext \
    libxfce4panel-2.0-dev libgtk-3-dev libx11-dev libxfixes-dev
```

## .deb package

Building the package also requires `fakeroot` and `dpkg-dev`. The maintainer
is taken from `DEBFULLNAME` and `DEBEMAIL` or, if unset, from your git identity.

```sh
tools/build-deb.sh                # creates dist/xfce4-hidemouse-plugin_<version>_<arch>.deb
sudo apt install ./dist/xfce4-hidemouse-plugin_*.deb
xfce4-panel -r
```

To uninstall it: `sudo apt remove xfce4-hidemouse-plugin`.

## Building and installing manually

```sh
meson setup build
ninja -C build
sudo meson install -C build
xfce4-panel -r          # restart the panel so it detects the plugin
```

To uninstall it:

```sh
sudo ninja -C build uninstall
xfce4-panel -r
```

### If the panel is not running

`xfce4-panel -r` only restarts a panel that is already running. If you get the
error `The name org.xfce.Panel was not provided by any .service files`, the
panel is not running. Accept the prompt to start it, if one appears, or start
it yourself:

```sh
setsid -f xfce4-panel >/dev/null 2>&1
```

## Adding the button

Right-click the panel → **Panel → Add New Items…** → **Hide Cursor**.

## Keyboard shortcut

```sh
tools/set-shortcut.sh                     # registers <Super>h
tools/set-shortcut.sh '<Primary><Alt>h'   # or any other shortcut
```

You can also set it up by hand in *Settings → Keyboard → Application
Shortcuts* with the command `hidemouse-toggle` (the button's context menu has a
shortcut to that window: *Configure keyboard shortcut…*).

`hidemouse-toggle` accepts `toggle` (the default), `hide` or `show`. Under the
hood it runs `xfce4-panel --plugin-event=hidemouse:<action>:bool:true`.

## License

[GPL-2.0-or-later](LICENSE)
