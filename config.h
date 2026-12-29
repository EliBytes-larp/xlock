#ifndef CONFIG_H
#define CONFIG_H

#include <X11/keysym.h>

static const char *wallpaper_path = "~/lswm/wp.jpg";
static const char *wallpaper_cmd  = "xwallpaper --zoom";

static const char *col_bg     = "#ebd5a7";
static const char *col_box_bg = "#fdfbf6";
static const char *col_border = "#80340a";
static const char *col_input  = "#24a846";
static const char *col_fail   = "#d14334";
static const char *col_text   = "#592205";

static const char *font_name  = "monospace:size=10";
static const int   border_px  = 2;
static const int   pad_x      = 14;
static const int   pad_y      = 8;

static const char *lbl_caps   = "CAPS";
static const char *box_open   = "[ ";
static const char *box_close  = " ]";
static const char  mask_char  = '*';
static const char *time_fmt   = "%H:%M";

static const KeySym toggle_key   = XK_Tab;
static const int    show_pass    = 0;
static const int    dpms_timeout = 10;
static const int    idle_timeout = 300;
static const size_t max_disp     = 256;

#endif
