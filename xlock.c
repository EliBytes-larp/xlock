#define _DEFAULT_SOURCE
#include <X11/Xlib.h>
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
#include <time.h>
#include <unistd.h>
#include "locker.h"

typedef struct {
	Display *dpy; Window root, win; Visual *vis; Colormap cmap;
	XftFont *font; XftDraw *xd; GC gc; XftColor fg;
	unsigned long box;
	int sw, sh;
} X;

static unsigned long pix(X *x, const char *hex)
{
	XColor c;
	return XAllocNamedColor(x->dpy, x->cmap, hex, &c, &c) ? c.pixel : BlackPixel(x->dpy, DefaultScreen(x->dpy));
}

static const char *gethash(void)
{
	struct passwd *pw = getpwuid(getuid());
	struct spwd *sp;
	const char *h;
	if (!pw) return NULL;
	h = pw->pw_passwd;
	if (!h || h[0] == 'x' || h[0] == '*') { sp = getspnam(pw->pw_name); h = sp ? sp->sp_pwdp : NULL; }
	return (h && h[0] && h[1] && h[2]) ? h : NULL;
}

static int xerr(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }

static int ok(const char *buf, const char *hash)
{
	const char *r = crypt(buf, hash);
	return r && !strcmp(r, hash);
}

static void draw(X *x, unsigned long bdr, const char *buf, size_t len, int show, int fail, int caps)
{
	char d[PASS_MAX], s[512];
	XGlyphInfo ext;
	int bw, bh, bx, by, n = 0;
	size_t m = len < sizeof(d) - 1 ? len : sizeof(d) - 1;

	if (show) memcpy(d, buf, m); else memset(d, mask_char, m);
	d[m] = 0;
	if (caps && lbl_caps && *lbl_caps) n += snprintf(s, sizeof(s), "%s%s", lbl_caps, sep);
	if (n < 0) n = 0;
	if (n < (int)sizeof(s)) n += snprintf(s + n, sizeof(s) - n, "%s%s%s%s%s", box_open, d, box_close, sep, fail ? ind_bad : ind_ok);
	if (n > (int)sizeof(s)) n = (int)sizeof(s);
	XftTextExtentsUtf8(x->dpy, x->font, (FcChar8 *)s, n, &ext);
	bw = ext.xOff + pad_x * 2;
	bh = x->font->ascent + x->font->descent + pad_y * 2;
	bx = (x->sw - bw) / 2;
	by = (x->sh - bh) / 2;
	XClearWindow(x->dpy, x->win);
	XSetForeground(x->dpy, x->gc, bdr);
	XFillRectangle(x->dpy, x->win, x->gc, bx - border_px, by - border_px, bw + border_px * 2, bh + border_px * 2);
	XSetForeground(x->dpy, x->gc, x->box);
	XFillRectangle(x->dpy, x->win, x->gc, bx, by, bw, bh);
	XftDrawStringUtf8(x->xd, &x->fg, x->font, bx + pad_x - ext.x, by + pad_y + x->font->ascent, (FcChar8 *)s, n);
	XFlush(x->dpy);
}

static void clr(char *buf, size_t *len)
{
	memset(buf, 0, PASS_MAX);
	*len = 0;
}

static int grab(X *x, Cursor cur)
{
	for (int i = 0; i < 100; i++) {
		if (XGrabKeyboard(x->dpy, x->root, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess) {
			for (int j = 0; j < 100; j++) {
				if (XGrabPointer(x->dpy, x->root, False, ButtonPressMask|ButtonReleaseMask|PointerMotionMask, GrabModeAsync, GrabModeAsync, None, cur, CurrentTime) == GrabSuccess)
					return 1;
				usleep(2000);
			}
			return 0;
		}
		usleep(2000);
	}
	return 0;
}

static int run_lock(const char *hash)
{
	X x = {0};
	XSetWindowAttributes wa;
	XColor dmy = {0};
	Pixmap bm;
	Cursor inv;
	struct pollfd pfd;
	XKeyboardState ks0;
	char buf[PASS_MAX] = "";
	size_t len = 0;
	int show = show_pass, off = 0, fail = 0, caps = 0, scr;
	unsigned long bdr, col_bdr, col_in, col_fl;
	time_t last;

	x.dpy = XOpenDisplay(NULL);
	if (!x.dpy) return 1;
	scr = DefaultScreen(x.dpy);
	x.sw = DisplayWidth(x.dpy, scr);
	x.sh = DisplayHeight(x.dpy, scr);
	x.root = RootWindow(x.dpy, scr);
	x.vis = DefaultVisual(x.dpy, scr);
	x.cmap = DefaultColormap(x.dpy, scr);
	x.box = pix(&x, col_box);
	col_bdr = pix(&x, col_border);
	col_in = pix(&x, col_input);
	col_fl = pix(&x, col_fail);
	if (!XftColorAllocName(x.dpy, x.vis, x.cmap, col_text, &x.fg)) { XCloseDisplay(x.dpy); return 1; }
	x.font = XftFontOpenName(x.dpy, scr, font_name);
	if (!x.font) { XftColorFree(x.dpy, x.vis, x.cmap, &x.fg); XCloseDisplay(x.dpy); return 1; }
	wa.override_redirect = True;
	wa.background_pixel = pix(&x, col_bg);
	wa.event_mask = ExposureMask|KeyPressMask|PointerMotionMask|ButtonPressMask|StructureNotifyMask;
	x.win = XCreateWindow(x.dpy, x.root, 0, 0, x.sw, x.sh, 0, DefaultDepth(x.dpy, scr), CopyFromParent, x.vis, CWOverrideRedirect|CWBackPixel|CWEventMask, &wa);
	bm = XCreateBitmapFromData(x.dpy, x.win, "\0", 1, 1);
	inv = XCreatePixmapCursor(x.dpy, bm, bm, &dmy, &dmy, 0, 0);
	XFreePixmap(x.dpy, bm);
	XDefineCursor(x.dpy, x.win, inv);
	x.gc = XCreateGC(x.dpy, x.win, 0, NULL);
	x.xd = XftDrawCreate(x.dpy, x.win, x.vis, x.cmap);
	XMapRaised(x.dpy, x.win);
	XSelectInput(x.dpy, x.root, SubstructureNotifyMask);
	if (!grab(&x, inv)) {
		XftDrawDestroy(x.xd); XFreeGC(x.dpy, x.gc); XFreeCursor(x.dpy, inv);
		XftFontClose(x.dpy, x.font); XftColorFree(x.dpy, x.vis, x.cmap, &x.fg); XCloseDisplay(x.dpy);
		return 1;
	}
	XGetKeyboardControl(x.dpy, &ks0);
	caps = (ks0.led_mask & 1) != 0;
	bdr = col_bdr;
	last = time(NULL);
	pfd.fd = ConnectionNumber(x.dpy);
	pfd.events = POLLIN;
	draw(&x, bdr, buf, len, show, fail, caps);

	for (;;) {
		while (XPending(x.dpy)) {
			XEvent ev;
			char ch[32];
			KeySym ks;
			int n;

			XNextEvent(x.dpy, &ev);
			if (ev.type == Expose || (ev.type == MapNotify && ev.xmap.window == x.win)) {
				XRaiseWindow(x.dpy, x.win);
				draw(&x, bdr, buf, len, show, fail, caps);
				continue;
			}
			if (ev.type == ConfigureNotify && ev.xconfigure.window == x.win) {
				if (ev.xconfigure.width > 0) x.sw = ev.xconfigure.width;
				if (ev.xconfigure.height > 0) x.sh = ev.xconfigure.height;
				draw(&x, bdr, buf, len, show, fail, caps);
				continue;
			}
			if (ev.type == CreateNotify || ev.type == CirculateNotify || (ev.type == MapNotify && ev.xmap.window != x.win)) {
				XRaiseWindow(x.dpy, x.win);
				continue;
			}
			if (ev.type == MotionNotify || ev.type == ButtonPress) {
				last = time(NULL);
				if (off) { DPMSForceLevel(x.dpy, DPMSModeOn); off = 0; draw(&x, bdr, buf, len, show, fail, caps); }
				continue;
			}
			if (ev.type != KeyPress) continue;

			last = time(NULL);
			if (off) { DPMSForceLevel(x.dpy, DPMSModeOn); off = 0; }
			n = XLookupString(&ev.xkey, ch, sizeof(ch), &ks, NULL);
			caps = (ev.xkey.state & LockMask) != 0;
			if (ks == XK_Caps_Lock) caps = !caps;

			if (ks == toggle_key) {
				show = !show;
			} else if (ks == XK_Return || ks == XK_KP_Enter) {
				buf[len] = 0;
				if (ok(buf, hash)) goto unlock;
				fail = 1;
				bdr = col_fl;
				draw(&x, bdr, buf, len, show, fail, caps);
				if (fail_sleep > 0) sleep(fail_sleep);
				while (XPending(x.dpy)) { XEvent e; XNextEvent(x.dpy, &e); }
				clr(buf, &len);
				fail = 0;
				bdr = col_bdr;
				draw(&x, bdr, buf, len, show, fail, caps);
				continue;
			} else if (ks == XK_Escape || ((ev.xkey.state & ControlMask) && (ks == XK_u || ks == XK_U))) {
				clr(buf, &len);
				fail = 0;
				bdr = col_bdr;
			} else if ((ev.xkey.state & ControlMask) && (ks == XK_w || ks == XK_W)) {
				while (len > 0 && buf[len - 1] == ' ') buf[--len] = 0;
				while (len > 0 && buf[len - 1] != ' ') buf[--len] = 0;
				fail = 0;
				bdr = len ? col_in : col_bdr;
			} else if (ks == XK_BackSpace) {
				if (len > 0) buf[--len] = 0;
				fail = 0;
				bdr = len ? col_in : col_bdr;
			} else if (n > 0 && !(ev.xkey.state & ControlMask) && len + (size_t)n < sizeof(buf)) {
				memcpy(buf + len, ch, n);
				len += (size_t)n;
				buf[len] = 0;
				fail = 0;
				bdr = col_in;
			} else {
				draw(&x, bdr, buf, len, show, fail, caps);
				continue;
			}
			draw(&x, bdr, buf, len, show, fail, caps);
		}
		if (poll(&pfd, 1, 1000) == 0) {
			time_t now = time(NULL);
			if (dpms_timeout > 0 && !off && now - last >= dpms_timeout) { DPMSForceLevel(x.dpy, DPMSModeOff); off = 1; }
			XRaiseWindow(x.dpy, x.win);
		}
	}

unlock:
	if (off) DPMSForceLevel(x.dpy, DPMSModeOn);
	memset(buf, 0, sizeof(buf));
	XUngrabPointer(x.dpy, CurrentTime);
	XUngrabKeyboard(x.dpy, CurrentTime);
	XftDrawDestroy(x.xd);
	XFreeGC(x.dpy, x.gc);
	XFreeCursor(x.dpy, inv);
	XftFontClose(x.dpy, x.font);
	XftColorFree(x.dpy, x.vis, x.cmap, &x.fg);
	XCloseDisplay(x.dpy);
	return 0;
}

static void watch(Display *dpy, Window w)
{
	Window r, p, *c = NULL;
	unsigned int n = 0;

	XSelectInput(dpy, w, SubstructureNotifyMask | KeyPressMask);
	if (XQueryTree(dpy, w, &r, &p, &c, &n)) {
		for (unsigned int i = 0; i < n; i++) watch(dpy, c[i]);
		if (c) XFree(c);
	}
}

static int fullscreen(Display *dpy, Window root)
{
	static Atom act, st, fs;
	static int init;
	Atom type;
	int fmt, on = 0;
	unsigned long n, left;
	unsigned char *p = NULL;
	Window w = None;

	if (!init) {
		act = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", True);
		st = XInternAtom(dpy, "_NET_WM_STATE", True);
		fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", True);
		init = 1;
	}
	if (act == None || st == None || fs == None) return 0;
	if (XGetWindowProperty(dpy, root, act, 0, 1, False, AnyPropertyType, &type, &fmt, &n, &left, &p) == Success && n == 1)
		w = *(Window *)p;
	if (p) { XFree(p); p = NULL; }
	if (!w || w == root) return 0;
	if (XGetWindowProperty(dpy, w, st, 0, 64, False, XA_ATOM, &type, &fmt, &n, &left, &p) == Success && type == XA_ATOM && fmt == 32) {
		Atom *a = (Atom *)p;
		for (unsigned long i = 0; i < n; i++) if (a[i] == fs) { on = 1; break; }
	}
	if (p) XFree(p);
	return on;
}

static int inhibited(Display *dpy, Window root)
{
	if (inhibit_fs && fullscreen(dpy, root)) return 1;
	return inhibit_cmd && *inhibit_cmd && system(inhibit_cmd) == 0;
}

static int run_daemon(const char *hash)
{
	Display *dpy = XOpenDisplay(NULL);
	Window root;
	struct pollfd pfd;
	int lx = -1, ly = -1;
	unsigned int lm = 0;
	time_t last;

	if (!dpy) return 1;
	root = DefaultRootWindow(dpy);
	watch(dpy, root);
	last = time(NULL);
	pfd.fd = ConnectionNumber(dpy);
	pfd.events = POLLIN;
	for (;;) {
		while (XPending(dpy)) {
			XEvent ev;
			XNextEvent(dpy, &ev);
			if (ev.type == CreateNotify) watch(dpy, ev.xcreatewindow.window);
			else if (ev.type == KeyPress) last = time(NULL);
		}
		{
			Window rr, cr;
			int rx, ry, wx, wy;
			unsigned int m;
			if (XQueryPointer(dpy, root, &rr, &cr, &rx, &ry, &wx, &wy, &m) && (rx != lx || ry != ly || m != lm)) {
				lx = rx; ly = ry; lm = m; last = time(NULL);
			}
		}
		if (idle_timeout > 0 && time(NULL) - last >= idle_timeout) {
			if (inhibited(dpy, root)) last = time(NULL);
			else { run_lock(hash); last = time(NULL); watch(dpy, root); }
		}
		poll(&pfd, 1, 250);
	}
}

int main(int argc, char **argv)
{
	const char *hash;

	if (argc > 2 || (argc == 2 && strcmp(argv[1], "-d"))) {
		fprintf(stderr, "usage: xlock [-d]\n");
		return 1;
	}
	hash = gethash();
	if (!hash || setgid(getgid()) != 0 || setuid(getuid()) != 0) return 1;
	XSetErrorHandler(xerr);
	return (argc == 2) ? run_daemon(hash) : run_lock(hash);
}
