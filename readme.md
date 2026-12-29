# xlock

Minimal X11 screen locker.

## Build

```sh
make
sudo make install
```

`make install` installs setuid root so `xlock` can read `/etc/shadow`.

## Usage

```sh
xlock
xlock -d 300
xlock -t 10
```

- `-d [seconds]`: run as an idle daemon (default 300)
- `-t seconds`: turn monitor off after idle seconds (default 10, 0 disables)

Keys:

- `Enter`: unlock
- `Tab`: toggle password visibility
- `Backspace`: delete
- `Esc` / `Ctrl+U`: clear

## Config

Edit `config.h` and rebuild.
