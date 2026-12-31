#ifndef LOCKER_H
#define LOCKER_H
#include <X11/keysym.h>

// Command run by the daemon to check for audio/activity inhibition.
// Exit status 0 means "inhibited": skip auto-lock for this idle cycle.
// Set to NULL or "" to disable command-based inhibition.
static const char *inhibit_cmd = "pactl list sink-inputs short 2>/dev/null | grep -q .";

// Screen background color (#RRGGBB).
static const char *col_bg     = "#1c1c1c";
// Password box fill color.
static const char *col_box    = "#262626";
// Box border color in normal/ready state.
static const char *col_border = "#5f87af";
// Box border color while typing input.
static const char *col_input  = "#d0d0d0";
// Box border color after a failed authentication attempt.
static const char *col_fail   = "#d75f5f";
// Text color used for prompt/labels inside the box.
static const char *col_text   = "#bcbcbc";

// Xft font name used for all lock-screen text.
static const char *font_name = "monospace:size=11";
// Border thickness in pixels around the password box.
static const int   border_px = 2;
// Horizontal padding inside the password box (pixels).
static const int   pad_x     = 18;
// Vertical padding inside the password box (pixels).
static const int   pad_y     = 10;

// Left bracket/string drawn before the password field.
static const char *box_open  = "[ ";
// Right bracket/string drawn after the password field.
static const char *box_close = " ]";
// Status indicator shown when ready/idle (no failure).
static const char *ind_ok    = "($)";
// Status indicator shown after a failed password attempt.
static const char *ind_bad   = "(!)";
// Label shown when Caps Lock is active; set to "" to hide.
static const char *lbl_caps  = "caps";
// Separator string placed between UI elements.
static const char *sep       = "  ";
// Character used to mask password input when hidden.
static const char  mask_char = '*';

// Key used to toggle password visibility (show/hide).
static const KeySym toggle_key   = XK_Tab;
// Initial password visibility: 0 = masked, 1 = visible plaintext.
static const int    show_pass    = 0;
// Daemon idle time in seconds before auto-locking (0 disables auto-lock).
static const int    idle_timeout = 300;
// Seconds of lock-screen inactivity before DPMS turns display off (0 disables).
static const int    dpms_timeout = 10;
// Seconds to wait after a wrong password before accepting input again.
static const int    fail_sleep   = 1;
// If nonzero, daemon skips auto-lock when the active window is fullscreen.
static const int    inhibit_fs   = 1;

// Maximum password length (including null terminator space in buffer usage).
#define PASS_MAX 128
#endif
