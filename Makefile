PREFIX = /usr/local
CC ?= cc

INCS = -I/usr/include/freetype2 -I/usr/local/include -I/usr/local/include/freetype2 -I/usr/X11R6/include
LIBS = -L/usr/local/lib -L/usr/X11R6/lib -lX11 -lXft -lXext -lcrypt
CFLAGS = -O2 -Wall -Wextra $(INCS)

all: xlock

xlock: xlock.c config.h
	$(CC) $(CFLAGS) xlock.c -o xlock $(LIBS)

install: all
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	cp -f xlock $(DESTDIR)$(PREFIX)/bin/xlock
	chown root:root $(DESTDIR)$(PREFIX)/bin/xlock
	chmod 4755 $(DESTDIR)$(PREFIX)/bin/xlock

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/xlock

clean:
	rm -f xlock

.PHONY: all install uninstall clean
