# xlock

tiny X11 screen locker.

## Build

```sh
make
sudo make clean install
```

## Usage

```sh
xlock
xlock -d
```

- `xlock`: lock now
- `xlock -d`: daemon, auto-lock after `idle_timeout`

Daemon mode skips lock while fullscreen or `inhibit_cmd` is active.
Set `wallpaper_cmd` in `config.h` to set a wallpaper on lock (example: `xwallpaper --zoom ~/pic.jpg`). If empty or unavailable, `col_bg` is used.
Display/status text is configurable in `config.h` (`box_open`, `box_close`, `ind_ok`, `ind_bad`, `sep`, etc.).

Keys: `Enter` unlock, `Tab` toggle visibility, `Backspace` delete, `Ctrl+W` delete word, `Esc`/`Ctrl+U` clear.

Config: edit `config.h` and rebuild.
