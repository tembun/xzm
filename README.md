# xzm

![](./xzm.mp4)

Screen zoomer application for X11.

## Build

### Dependencies
- libX11
- libXrender
- [`bmake(1)`](https://man.archlinux.org/man/bmake.1.en) (for Linux only)

### BSD
```console
$ make
```

### Linux
```
$ bmake
```

## Install

### BSD
```console
# make install
```

### Linux
```console
# bmake install
```

## Controls
| Control       | Description           |
|--------------|---------------------|
| <kbd>q</kbd> | Quit the application |
| Scroll wheel | Zoom in/out            |

## Customization

### Binding to a key

You can bind this program to any keyboard shortcut using [`xbindkeys(1)`](https://wiki.archlinux.org/title/Xbindkeys):

Configuration file: `~/.xbindkeysrc`
```bash
# (Control + Tab) screen zoomer
"xzm"
m:0x4 + c:23
```

Use `xbindkeys -k` to identify key code for you key that should be used in the configuration file.
