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
#include <time.h>
#include <unistd.h>
#include "config.h"

typedef struct {
	Display *dpy; Window root, win; Visual *vis; Colormap cmap;
	XftFont *font; XftDraw *xd; GC gc; XftColor fg;
	unsigned long bg, box, border, input, fail;
	int scr, sw, sh;
} Lock;

static unsigned long pix(Lock *l, const char *hex)
{
	XColor c;
	return XAllocNamedColor(l->dpy, l->cmap, hex, &c, &c) ? c.pixel : BlackPixel(l->dpy, l->scr);
}

static const char *gethash(void)
{
	struct passwd *pw = getpwuid(getuid());
	struct spwd *sp; const char *h;
	if (!pw) return NULL;
	h = pw->pw_passwd;
	if (!h || !strcmp(h, "x") || !strcmp(h, "*")) { sp = getspnam(pw->pw_name); h = sp ? sp->sp_pwdp : NULL; }
	return (h && h[0] && h[1] && h[2]) ? h : NULL;
}

static int ok(const char *buf, const char *hash)
{
	const char *r = crypt(buf, hash);
	return r && !strcmp(r, hash);
}

static Pixmap rootpix(Lock *l)
{
	Atom a, type; int fmt; unsigned long n, left; unsigned char *p = NULL; Pixmap pm = None;
	if (!wallpaper_cmd || !*wallpaper_cmd) return None;
	system(wallpaper_cmd);
	a = XInternAtom(l->dpy, "_XROOTPMAP_ID", True);
	if (a == None) return None;
	if (XGetWindowProperty(l->dpy, l->root, a, 0, 1, False, XA_PIXMAP, &type, &fmt, &n, &left, &p) == Success) {
		if (type == XA_PIXMAP && fmt == 32 && n == 1) pm = *(Pixmap *)p;
		if (p) XFree(p);
	}
	return pm;
}

static void draw(Lock *l, unsigned long bdr, const char *buf, size_t len, int show, int caps, int good)
{
	char t[64] = "", d[PASS_MAX], s[320];
	size_t n = len < sizeof(d) - 1 ? len : sizeof(d) - 1;
	XGlyphInfo ext; int bw, bh, bx, by, o = 0;

	if (show) memcpy(d, buf, n); else memset(d, mask_char, n);
	d[n] = '\0';
	if (time_fmt && *time_fmt) { time_t now = time(NULL); strftime(t, sizeof(t), time_fmt, localtime(&now)); }
	if (t[0]) o += snprintf(s + o, sizeof(s) - o, "%s%s", t, sep);
	o += snprintf(s + o, sizeof(s) - o, "%s%s%s%s%s", box_open, d, box_close, sep, good ? ind_ok : ind_bad);
	if (caps && lbl_caps && *lbl_caps) snprintf(s + o, sizeof(s) - o, "%s%s", sep, lbl_caps);

	XftTextExtentsUtf8(l->dpy, l->font, (FcChar8 *)s, strlen(s), &ext);
	bw = ext.xOff + pad_x * 2; bh = l->font->ascent + l->font->descent + pad_y * 2;
	bx = (l->sw - bw) / 2; by = (l->sh - bh) / 2;
	XClearWindow(l->dpy, l->win);
	XSetForeground(l->dpy, l->gc, bdr);
	XFillRectangle(l->dpy, l->win, l->gc, bx - border_px, by - border_px, bw + border_px * 2, bh + border_px * 2);
	XSetForeground(l->dpy, l->gc, l->box);
	XFillRectangle(l->dpy, l->win, l->gc, bx, by, bw, bh);
	XftDrawStringUtf8(l->xd, &l->fg, l->font, bx + pad_x - ext.x, by + pad_y + l->font->ascent, (FcChar8 *)s, strlen(s));
	XFlush(l->dpy);
}

static int grab(Lock *l, Cursor cur)
{
	int i;
	for (i = 0; i < 200; i++) { if (XGrabKeyboard(l->dpy, l->root, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess) goto k; usleep(5000); }
	return 0;
k:	for (i = 0; i < 200; i++) { if (XGrabPointer(l->dpy, l->root, False, ButtonPressMask|ButtonReleaseMask|PointerMotionMask, GrabModeAsync, GrabModeAsync, None, cur, CurrentTime) == GrabSuccess) return 1; usleep(5000); }
	return 0;
}

static void clr(char *buf, size_t *len, int *good, const char *hash) { memset(buf, 0, PASS_MAX); *len = 0; *good = ok(buf, hash); }

static int run_lock(const char *hash)
{
	Lock l = {0}; XSetWindowAttributes wa; Pixmap bm; Cursor inv; XColor dmy = {0};
	char buf[PASS_MAX] = ""; size_t len = 0; int show = show_pass, caps = 0, off = 0, good = 0;
	unsigned long bdr; unsigned int ind = 0; time_t last = time(NULL); struct pollfd pfd;

	l.dpy = XOpenDisplay(NULL);
	if (!l.dpy) return 1;
	l.scr = DefaultScreen(l.dpy); l.sw = DisplayWidth(l.dpy, l.scr); l.sh = DisplayHeight(l.dpy, l.scr);
	l.root = RootWindow(l.dpy, l.scr); l.vis = DefaultVisual(l.dpy, l.scr); l.cmap = DefaultColormap(l.dpy, l.scr);
	l.bg = pix(&l, col_bg); l.box = pix(&l, col_box); l.border = pix(&l, col_border); l.input = pix(&l, col_input); l.fail = pix(&l, col_fail);
	if (!XftColorAllocName(l.dpy, l.vis, l.cmap, col_text, &l.fg)) { XCloseDisplay(l.dpy); return 1; }
	l.font = XftFontOpenName(l.dpy, l.scr, font_name);
	if (!l.font) { XftColorFree(l.dpy, l.vis, l.cmap, &l.fg); XCloseDisplay(l.dpy); return 1; }

	wa.override_redirect = True; wa.background_pixel = l.bg;
	wa.event_mask = ExposureMask|KeyPressMask|PointerMotionMask|ButtonPressMask|StructureNotifyMask;
	l.win = XCreateWindow(l.dpy, l.root, 0, 0, l.sw, l.sh, 0, DefaultDepth(l.dpy, l.scr), CopyFromParent, l.vis, CWOverrideRedirect|CWBackPixel|CWEventMask, &wa);
	{ Pixmap bgpm = rootpix(&l); if (bgpm != None) XSetWindowBackgroundPixmap(l.dpy, l.win, bgpm); }
	bm = XCreateBitmapFromData(l.dpy, l.win, "\0", 1, 1); inv = XCreatePixmapCursor(l.dpy, bm, bm, &dmy, &dmy, 0, 0); XFreePixmap(l.dpy, bm);
	XDefineCursor(l.dpy, l.win, inv); l.gc = XCreateGC(l.dpy, l.win, 0, NULL); l.xd = XftDrawCreate(l.dpy, l.win, l.vis, l.cmap);
	XMapRaised(l.dpy, l.win);
	if (!grab(&l, inv)) { XftDrawDestroy(l.xd); XFreeGC(l.dpy, l.gc); XFreeCursor(l.dpy, inv); XftFontClose(l.dpy, l.font); XftColorFree(l.dpy, l.vis, l.cmap, &l.fg); XCloseDisplay(l.dpy); return 1; }
	if (XkbGetIndicatorState(l.dpy, XkbUseCoreKbd, &ind) == Success) caps = (ind & 1) != 0;
	bdr = l.border; good = ok(buf, hash);
	pfd.fd = ConnectionNumber(l.dpy); pfd.events = POLLIN;
	draw(&l, bdr, buf, len, show, caps, good);

	for (;;) {
		while (XPending(l.dpy)) {
			XEvent ev; char ch[32]; KeySym ks; int n;
			XNextEvent(l.dpy, &ev);
			if (ev.type == Expose || ev.type == MapNotify) { XRaiseWindow(l.dpy, l.win); draw(&l, bdr, buf, len, show, caps, good); continue; }
			if (ev.type == ConfigureNotify) { if (ev.xconfigure.width > 0) l.sw = ev.xconfigure.width; if (ev.xconfigure.height > 0) l.sh = ev.xconfigure.height; draw(&l, bdr, buf, len, show, caps, good); continue; }
			if (ev.type == MotionNotify || ev.type == ButtonPress) { last = time(NULL); if (off) { DPMSForceLevel(l.dpy, DPMSModeOn); off = 0; } continue; }
			if (ev.type != KeyPress) continue;
			last = time(NULL); if (off) { DPMSForceLevel(l.dpy, DPMSModeOn); off = 0; }
			n = XLookupString(&ev.xkey, ch, sizeof(ch), &ks, NULL);
			caps = (ev.xkey.state & LockMask) != 0; if (ks == XK_Caps_Lock) caps = !caps;
			if (ks == toggle_key) { show = !show; }
			else if (ks == XK_Return || ks == XK_KP_Enter) {
				buf[len] = '\0';
				if (ok(buf, hash)) goto unlock;
				bdr = l.fail; draw(&l, bdr, buf, len, show, caps, 0);
				if (fail_sleep > 0) sleep(fail_sleep);
				while (XPending(l.dpy)) { XEvent e; XNextEvent(l.dpy, &e); }
				clr(buf, &len, &good, hash); bdr = l.border; draw(&l, bdr, buf, len, show, caps, good); continue;
			} else if (ks == XK_Escape || ((ev.xkey.state & ControlMask) && (ks == XK_u || ks == XK_U))) { clr(buf, &len, &good, hash); bdr = l.border; }
			else if ((ev.xkey.state & ControlMask) && (ks == XK_w || ks == XK_W)) { while (len > 0 && buf[len-1] == ' ') buf[--len] = '\0'; while (len > 0 && buf[len-1] != ' ') buf[--len] = '\0'; bdr = len ? l.input : l.border; good = ok(buf, hash); }
			else if (ks == XK_BackSpace) { if (len > 0) buf[--len] = '\0'; bdr = len ? l.input : l.border; good = ok(buf, hash); }
			else if (n > 0 && !(ev.xkey.state & ControlMask) && len + (size_t)n < sizeof(buf)) { memcpy(buf + len, ch, n); len += (size_t)n; bdr = l.input; good = ok(buf, hash); }
			draw(&l, bdr, buf, len, show, caps, good);
		}
		if (poll(&pfd, 1, 1000) == 0) {
			if (dpms_timeout > 0 && !off && time(NULL) - last >= dpms_timeout) { DPMSForceLevel(l.dpy, DPMSModeOff); off = 1; }
			if (!off) draw(&l, bdr, buf, len, show, caps, good);
		}
	}
unlock:
	if (off) DPMSForceLevel(l.dpy, DPMSModeOn);
	memset(buf, 0, sizeof(buf));
	XUngrabPointer(l.dpy, CurrentTime); XUngrabKeyboard(l.dpy, CurrentTime);
	XftDrawDestroy(l.xd); XFreeGC(l.dpy, l.gc); XFreeCursor(l.dpy, inv);
	XftFontClose(l.dpy, l.font); XftColorFree(l.dpy, l.vis, l.cmap, &l.fg); XCloseDisplay(l.dpy);
	return 0;
}

static int xerr(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }

static void watch(Display *dpy, Window w)
{
	Window r, p, *c = NULL; unsigned int n = 0;
	XSelectInput(dpy, w, SubstructureNotifyMask | KeyPressMask);
	if (XQueryTree(dpy, w, &r, &p, &c, &n)) { for (unsigned int i = 0; i < n; i++) watch(dpy, c[i]); if (c) XFree(c); }
}

static int fullscreen(Display *dpy, Window root)
{
	static Atom act, st, fs; static int init; Atom type; int fmt, on = 0; unsigned long n, left; unsigned char *p = NULL; Window w = None;
	if (!init) { act = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", True); st = XInternAtom(dpy, "_NET_WM_STATE", True); fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", True); init = 1; }
	if (act == None || st == None || fs == None) return 0;
	if (XGetWindowProperty(dpy, root, act, 0, 1, False, AnyPropertyType, &type, &fmt, &n, &left, &p) == Success && n == 1) w = *(Window *)p;
	if (p) { XFree(p); p = NULL; }
	if (!w || w == root) return 0;
	if (XGetWindowProperty(dpy, w, st, 0, 64, False, XA_ATOM, &type, &fmt, &n, &left, &p) == Success && type == XA_ATOM && fmt == 32) {
		Atom *a = (Atom *)p; for (unsigned long i = 0; i < n; i++) if (a[i] == fs) { on = 1; break; }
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
	Display *dpy = XOpenDisplay(NULL); Window root; struct pollfd pfd; int lx = -1, ly = -1; unsigned int lm = 0; time_t last;
	if (!dpy) return 1;
	XSetErrorHandler(xerr); root = DefaultRootWindow(dpy); watch(dpy, root);
	last = time(NULL); pfd.fd = ConnectionNumber(dpy); pfd.events = POLLIN;
	for (;;) {
		while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); if (ev.type == CreateNotify) watch(dpy, ev.xcreatewindow.window); else if (ev.type == KeyPress) last = time(NULL); }
		{ Window rr, cr; int rx, ry, wx, wy; unsigned int m; if (XQueryPointer(dpy, root, &rr, &cr, &rx, &ry, &wx, &wy, &m) && (rx != lx || ry != ly || m != lm)) { lx = rx; ly = ry; lm = m; last = time(NULL); } }
		if (idle_timeout > 0 && time(NULL) - last >= idle_timeout) { if (inhibited(dpy, root)) last = time(NULL); else { run_lock(hash); last = time(NULL); watch(dpy, root); } }
		poll(&pfd, 1, 250);
	}
}

int main(int argc, char **argv)
{
	const char *hash;
	if (argc > 2 || (argc == 2 && strcmp(argv[1], "-d"))) { fprintf(stderr, "usage: xlock [-d]\n"); return 1; }
	hash = gethash();
	if (!hash) return 1;
	if (setgid(getgid()) != 0 || setuid(getuid()) != 0) return 1;
	return (argc == 2) ? run_daemon(hash) : run_lock(hash);
}
