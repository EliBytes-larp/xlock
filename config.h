#ifndef CONFIG_H
#define CONFIG_H

#include <X11/keysym.h>

/* command run before auto-lock in daemon mode; exit 0 = inhibit lock */
static const char *inhibit_cmd = "pactl list sink-inputs short 2>/dev/null | grep -q .";

/* wallpaper command, "" to disable (example: "xwallpaper --zoom ~/pic.jpg") */
static const char *wallpaper_cmd = "";

/* colors */
static const char *col_bg     = "#111318";
static const char *col_box    = "#1b1f27";
static const char *col_border = "#7aa2f7";
static const char *col_input  = "#9ece6a";
static const char *col_fail   = "#f7768e";
static const char *col_text   = "#c0caf5";

/* font and layout */
static const char *font_name = "monospace:size=11";
static const int   border_px = 2;
static const int   pad_x     = 18;
static const int   pad_y     = 10;

/* display */
static const char *box_open = "[ ";
static const char *box_close = " ]";
static const char *ind_ok   = "($)";
static const char *ind_bad  = "(!)";
static const char *lbl_caps = "caps";
static const char *sep      = "  ";
static const char  mask_char = '*';
static const char *time_fmt = "%H:%M"; /* strftime format, "" to disable */

/* behavior */
static const KeySym toggle_key   = XK_Tab; /* toggle password visibility */
static const int    show_pass    = 0;      /* 1 = show password by default */
static const int    idle_timeout = 300;    /* seconds before auto-lock (-d) */
static const int    dpms_timeout = 10;     /* seconds before monitor off, 0 off */
static const int    fail_sleep   = 1;      /* seconds to wait after wrong pass */
static const int    inhibit_fs   = 1;      /* 1 = don't lock fullscreen windows */

#define PASS_MAX 128

#endif
