# xlock

A tiny X11 screen locker written in C.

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

Config: edit `locker.h` and rebuild.
