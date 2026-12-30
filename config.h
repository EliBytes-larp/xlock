#ifndef CONFIG_H
#define CONFIG_H

#include <X11/keysym.h>

/* Daemon & Auto-Lock */
static const char *inhibit_cmd = "pactl list sink-inputs short 2>/dev/null | grep -q ."; /* Exit 0 = skip auto-lock */

/* Colors (#RRGGBB) */
static const char *col_bg     = "#1c1c1c"; /* Main screen background */
static const char *col_box    = "#262626"; /* Prompt box background */
static const char *col_border = "#5f87af"; /* Box border accent */
static const char *col_input  = "#eeeeee"; /* Active password / input text */
static const char *col_fail   = "#d75f5f"; /* Failed attempt indicator */
static const char *col_text   = "#bcbcbc"; /* Primary status & label text */

/* Font & Layout */
static const char *font_name = "monospace:size=11";
static const int   border_px = 2;          /* Box border thickness (px) */
static const int   pad_x     = 18;         /* Horizontal box padding (px) */
static const int   pad_y     = 10;         /* Vertical box padding (px) */

/* Display Elements */
static const char *box_open  = "[ ";       /* Left prompt bracket */
static const char *box_close = " ]";       /* Right prompt bracket */
static const char *ind_ok    = "($)";      /* Ready / normal status icon */
static const char *ind_bad   = "(!)";      /* Auth failure status icon */
static const char *lbl_caps  = "caps";     /* Caps Lock warning label */
static const char *sep       = "  ";       /* Element separator */
static const char  mask_char = '*';        /* Password mask character */

/* Behavior & Timeouts */
static const KeySym toggle_key   = XK_Tab; /* Key to toggle password visibility */
static const int    show_pass    = 0;      /* 1 = show plaintext by default, 0 = mask */
static const int    idle_timeout = 300;    /* Seconds of inactivity before auto-lock */
static const int    dpms_timeout = 10;     /* Seconds before turning off display when locked */
static const int    fail_sleep   = 1;      /* Delay (sec) after wrong password */
static const int    inhibit_fs   = 1;      /* 1 = skip auto-lock if fullscreen window is active */

#define PASS_MAX 128                       /* Maximum password buffer length */

#endif
