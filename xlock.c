#define _DEFAULT_SOURCE
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xft/Xft.h>
#include <X11/extensions/dpms.h>
#include <X11/keysym.h>
#include <crypt.h>
#include <poll.h>
#include <pwd.h>
#include <shadow.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "config.h"

typedef struct {
	Display *dpy;
	Window root, win;
	Visual *vis;
	Colormap cmap;
	XftFont *font;
	XftColor fg;
	Pixmap bgpm;
	unsigned long bg, box, border, input, fail;
	int scr, sw, sh;
} Lock;

static unsigned long color(Lock *l, const char *hex)
{
	XColor c;

	if (!XAllocNamedColor(l->dpy, l->cmap, hex, &c, &c))
		return BlackPixel(l->dpy, l->scr);
	return c.pixel;
}

static Pixmap rootpix(Lock *l)
{
	Atom a, type;
	int fmt;
	unsigned long n, left;
	unsigned char *p = NULL;
	Pixmap pm = None;
	char path[1024], cmd[1280];
	const char *home, *wp = wallpaper_path;

	if (!wp || !*wp)
		return None;
	if (wp[0] == '~' && (wp[1] == '/' || !wp[1])) {
		home = getenv("HOME");
		if (!home)
			return None;
		snprintf(path, sizeof(path), "%s%s", home, wp + 1);
	} else {
		snprintf(path, sizeof(path), "%s", wp);
	}
	{
		struct stat st;
		if (stat(path, &st) || S_ISDIR(st.st_mode))
			return None;
	}
	if (wallpaper_cmd && *wallpaper_cmd) {
		snprintf(cmd, sizeof(cmd), "%s \"%s\"", wallpaper_cmd, path);
		if (system(cmd) != 0)
			return None;
	}
	a = XInternAtom(l->dpy, "_XROOTPMAP_ID", True);
	if (a == None)
		return None;
	if (XGetWindowProperty(l->dpy, l->root, a, 0, 1, False, XA_PIXMAP,
			&type, &fmt, &n, &left, &p) == Success) {
		if (type == XA_PIXMAP && fmt == 32 && n == 1)
			pm = *(Pixmap *)p;
		if (p)
			XFree(p);
	}
	return pm;
}

static const char *gethash(void)
{
	struct passwd *pw = getpwuid(getuid());
	struct spwd *sp;
	const char *h;

	if (!pw)
		return NULL;
	h = pw->pw_passwd;
	if (!h || !strcmp(h, "x") || !strcmp(h, "*")) {
		sp = getspnam(pw->pw_name);
		h = sp ? sp->sp_pwdp : NULL;
	}
	return (h && h[0] && h[1] && h[2]) ? h : NULL;
}

static void draw(Lock *l, unsigned long bdr, const char *buf, size_t len, int show, int caps)
{
	char t[64] = "", d[512], s[768];
	size_t n = len;
	XGlyphInfo ext;
	GC gc;
	XftDraw *xd;
	Pixmap pm;
	int bw, bh, bx, by;

	if (n > max_disp)
		n = max_disp;
	if (n > sizeof(d) - 1)
		n = sizeof(d) - 1;
	if (show)
		memcpy(d, buf, n);
	else
		memset(d, mask_char, n);
	d[n] = '\0';
	if (time_fmt && *time_fmt) {
		time_t now = time(NULL);
		strftime(t, sizeof(t), time_fmt, localtime(&now));
	}
	if (t[0])
		snprintf(s, sizeof(s), "%s%s%s%s%s %s",
			(caps && lbl_caps && *lbl_caps) ? lbl_caps : "",
			(caps && lbl_caps && *lbl_caps) ? " " : "",
			box_open, d, box_close, t);
	else
		snprintf(s, sizeof(s), "%s%s%s%s%s",
			(caps && lbl_caps && *lbl_caps) ? lbl_caps : "",
			(caps && lbl_caps && *lbl_caps) ? " " : "",
			box_open, d, box_close);

	XftTextExtentsUtf8(l->dpy, l->font, (FcChar8 *)s, strlen(s), &ext);
	bw = ext.xOff + pad_x * 2;
	bh = l->font->ascent + l->font->descent + pad_y * 2;
	bx = (l->sw - bw) / 2;
	by = (l->sh - bh) / 2;

	pm = XCreatePixmap(l->dpy, l->win, l->sw, l->sh, DefaultDepth(l->dpy, l->scr));
	gc = XCreateGC(l->dpy, pm, 0, NULL);
	if (l->bgpm != None)
		XCopyArea(l->dpy, l->bgpm, pm, gc, 0, 0, l->sw, l->sh, 0, 0);
	else {
		XSetForeground(l->dpy, gc, l->bg);
		XFillRectangle(l->dpy, pm, gc, 0, 0, l->sw, l->sh);
	}
	XSetForeground(l->dpy, gc, bdr);
	XFillRectangle(l->dpy, pm, gc, bx - border_px, by - border_px, bw + border_px * 2, bh + border_px * 2);
	XSetForeground(l->dpy, gc, l->box);
	XFillRectangle(l->dpy, pm, gc, bx, by, bw, bh);

	xd = XftDrawCreate(l->dpy, pm, l->vis, l->cmap);
	XftDrawStringUtf8(xd, &l->fg, l->font, bx + pad_x - ext.x, by + pad_y + l->font->ascent,
		(FcChar8 *)s, strlen(s));
	XftDrawDestroy(xd);
	XCopyArea(l->dpy, pm, l->win, gc, 0, 0, l->sw, l->sh, 0, 0);
	XFreeGC(l->dpy, gc);
	XFreePixmap(l->dpy, pm);
	XSync(l->dpy, False);
}

static int grabinput(Lock *l, Cursor cur)
{
	int i;

	for (i = 0; i < 200; i++) {
		if (XGrabKeyboard(l->dpy, l->root, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess)
			break;
		usleep(5000);
	}
	if (i == 200)
		return 0;
	for (i = 0; i < 200; i++) {
		if (XGrabPointer(l->dpy, l->root, False, ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
				GrabModeAsync, GrabModeAsync, None, cur, CurrentTime) == GrabSuccess)
			return 1;
		usleep(5000);
	}
	return 0;
}

static int run_lock(const char *hash, int dpms_sec)
{
	Lock l = {0};
	XSetWindowAttributes wa;
	Pixmap bm;
	Cursor inv;
	XColor dmy = {0};
	char buf[512];
	size_t len = 0;
	int show = show_pass, caps = 0, dpms_off = 0;
	unsigned long bdr;
	unsigned int ind = 0;
	time_t last = time(NULL);
	struct pollfd pfd;

	l.dpy = XOpenDisplay(NULL);
	if (!l.dpy)
		return 1;
	l.scr = DefaultScreen(l.dpy);
	l.sw = DisplayWidth(l.dpy, l.scr);
	l.sh = DisplayHeight(l.dpy, l.scr);
	l.root = RootWindow(l.dpy, l.scr);
	l.vis = DefaultVisual(l.dpy, l.scr);
	l.cmap = DefaultColormap(l.dpy, l.scr);
	l.bg = color(&l, col_bg);
	l.box = color(&l, col_box_bg);
	l.border = color(&l, col_border);
	l.input = color(&l, col_input);
	l.fail = color(&l, col_fail);
	l.bgpm = rootpix(&l);
	if (!XftColorAllocName(l.dpy, l.vis, l.cmap, col_text, &l.fg)) {
		XCloseDisplay(l.dpy);
		return 1;
	}
	l.font = XftFontOpenName(l.dpy, l.scr, font_name);
	if (!l.font) {
		XftColorFree(l.dpy, l.vis, l.cmap, &l.fg);
		XCloseDisplay(l.dpy);
		return 1;
	}

	wa.override_redirect = True;
	wa.background_pixel = l.bg;
	wa.event_mask = ExposureMask | KeyPressMask | PointerMotionMask | ButtonPressMask | StructureNotifyMask;
	l.win = XCreateWindow(l.dpy, l.root, 0, 0, l.sw, l.sh, 0, DefaultDepth(l.dpy, l.scr),
		CopyFromParent, l.vis, CWOverrideRedirect | CWBackPixel | CWEventMask, &wa);
	bm = XCreateBitmapFromData(l.dpy, l.win, "\0", 1, 1);
	inv = XCreatePixmapCursor(l.dpy, bm, bm, &dmy, &dmy, 0, 0);
	XFreePixmap(l.dpy, bm);
	XDefineCursor(l.dpy, l.win, inv);
	XMapRaised(l.dpy, l.win);

	if (!grabinput(&l, inv)) {
		XFreeCursor(l.dpy, inv);
		XftFontClose(l.dpy, l.font);
		XftColorFree(l.dpy, l.vis, l.cmap, &l.fg);
		XCloseDisplay(l.dpy);
		return 1;
	}

	if (XkbGetIndicatorState(l.dpy, XkbUseCoreKbd, &ind) == Success)
		caps = (ind & 1) != 0;
	bdr = l.border;
	memset(buf, 0, sizeof(buf));
	pfd.fd = ConnectionNumber(l.dpy);
	pfd.events = POLLIN;
	draw(&l, bdr, buf, len, show, caps);

	for (;;) {
		while (XPending(l.dpy)) {
			XEvent ev;
			char ch[32];
			KeySym ks;
			int n;

			XNextEvent(l.dpy, &ev);
			if (ev.type == Expose || ev.type == MapNotify) {
				draw(&l, bdr, buf, len, show, caps);
				continue;
			}
			if (ev.type == MotionNotify || ev.type == ButtonPress) {
				last = time(NULL);
				if (dpms_off) {
					DPMSForceLevel(l.dpy, DPMSModeOn);
					dpms_off = 0;
				}
				continue;
			}
			if (ev.type != KeyPress)
				continue;

			last = time(NULL);
			if (dpms_off) {
				DPMSForceLevel(l.dpy, DPMSModeOn);
				dpms_off = 0;
			}
			n = XLookupString(&ev.xkey, ch, sizeof(ch), &ks, NULL);
			caps = (ev.xkey.state & LockMask) != 0;
			if (ks == XK_Caps_Lock)
				caps = !caps;

			if (ks == toggle_key) {
				show = !show;
			} else if (ks == XK_Return || ks == XK_KP_Enter) {
				const char *res;
				buf[len] = '\0';
				res = crypt(buf, hash);
				memset(buf, 0, sizeof(buf));
				len = 0;
				if (res && strcmp(res, hash) == 0)
					goto unlock;
				bdr = l.fail;
			} else if (ks == XK_Escape || ((ev.xkey.state & ControlMask) && (ks == XK_u || ks == XK_U))) {
				memset(buf, 0, sizeof(buf));
				len = 0;
				bdr = l.border;
			} else if (ks == XK_BackSpace) {
				if (len > 0)
					buf[--len] = '\0';
				bdr = len ? l.input : l.border;
			} else if (n > 0 && !(ev.xkey.state & ControlMask) && len + (size_t)n < sizeof(buf)) {
				memcpy(buf + len, ch, n);
				len += (size_t)n;
				bdr = l.input;
			}
			draw(&l, bdr, buf, len, show, caps);
		}
		if (poll(&pfd, 1, 1000) == 0) {
			if (dpms_sec > 0 && !dpms_off && time(NULL) - last >= dpms_sec) {
				DPMSForceLevel(l.dpy, DPMSModeOff);
				dpms_off = 1;
			}
			if (!dpms_off)
				draw(&l, bdr, buf, len, show, caps);
		}
	}

unlock:
	if (dpms_off)
		DPMSForceLevel(l.dpy, DPMSModeOn);
	memset(buf, 0, sizeof(buf));
	XUngrabPointer(l.dpy, CurrentTime);
	XUngrabKeyboard(l.dpy, CurrentTime);
	XFreeCursor(l.dpy, inv);
	XftFontClose(l.dpy, l.font);
	XftColorFree(l.dpy, l.vis, l.cmap, &l.fg);
	XCloseDisplay(l.dpy);
	return 0;
}

static int xerr(Display *d, XErrorEvent *e)
{
	(void)d;
	(void)e;
	return 0;
}

static void watch(Display *dpy, Window w)
{
	Window r, p, *c = NULL;
	unsigned int n = 0;

	XSelectInput(dpy, w, SubstructureNotifyMask | KeyPressMask);
	if (XQueryTree(dpy, w, &r, &p, &c, &n)) {
		for (unsigned int i = 0; i < n; i++)
			watch(dpy, c[i]);
		if (c)
			XFree(c);
	}
}

static int run_daemon(const char *hash, int idle_sec, int dpms_sec)
{
	Display *dpy = XOpenDisplay(NULL);
	Window root;
	struct pollfd pfd;
	int lx = -1, ly = -1;
	unsigned int lm = 0;
	time_t last;

	if (!dpy)
		return 1;
	XSetErrorHandler(xerr);
	root = DefaultRootWindow(dpy);
	watch(dpy, root);
	last = time(NULL);
	pfd.fd = ConnectionNumber(dpy);
	pfd.events = POLLIN;

	for (;;) {
		while (XPending(dpy)) {
			XEvent ev;
			XNextEvent(dpy, &ev);
			if (ev.type == CreateNotify)
				watch(dpy, ev.xcreatewindow.window);
			else if (ev.type == KeyPress)
				last = time(NULL);
		}
		{
			Window rr, cr;
			int rx, ry, wx, wy;
			unsigned int m;
			if (XQueryPointer(dpy, root, &rr, &cr, &rx, &ry, &wx, &wy, &m) &&
					(rx != lx || ry != ly || m != lm)) {
				lx = rx;
				ly = ry;
				lm = m;
				last = time(NULL);
			}
		}
		if (idle_sec > 0 && time(NULL) - last >= idle_sec) {
			run_lock(hash, dpms_sec);
			last = time(NULL);
			watch(dpy, root);
		}
		poll(&pfd, 1, 500);
	}
}

int main(int argc, char **argv)
{
	int daemon = 0, idle = idle_timeout, dpms = dpms_timeout;
	const char *hash;
	int i;

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-d")) {
			daemon = 1;
			if (i + 1 < argc && argv[i + 1][0] != '-')
				idle = atoi(argv[++i]);
		} else if (!strcmp(argv[i], "-t") && i + 1 < argc) {
			dpms = atoi(argv[++i]);
		} else {
			fprintf(stderr, "usage: xlock [-d [seconds]] [-t seconds]\n");
			return 1;
		}
	}
	hash = gethash();
	if (!hash)
		return 1;
	if (setgid(getgid()) != 0 || setuid(getuid()) != 0)
		return 1;
	return daemon ? run_daemon(hash, idle, dpms) : run_lock(hash, dpms);
}
