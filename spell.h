#ifndef SPELL_H
#define SPELL_H

#include <X11/Xlib.h>
#include <X11/keysym.h>

// Types
enum { ACT_NONE, ACT_UP, ACT_DOWN, ACT_SELECT, ACT_BACKSPACE, ACT_CLEAR, ACT_EXIT };
typedef struct { unsigned int mod; KeySym keysym; int action; } Key;
typedef struct { unsigned int mod; unsigned int button; int action; } Mouse;
typedef struct { const char *name; const char *dir; const char *cmd; const char *icon; } App;

// Font & Prompt
static const char *FONT        = "monospace:size=11";
static const char *PROMPT      = "> ";

// Window
// WIN_X / WIN_Y:
//   -1 = center
//   -2 = left/top edge
//   -3 = right/bottom edge
//   >=0 = exact pixel position
static const int   WIN_X       = -1;
static const int   WIN_Y       = -1;
static const int   WIN_WIDTH   = 500;
static const int   WIN_HEIGHT  = 0; // 0 = auto height from LINES
static const int   LINES       = 5;

// Spacing & Border
static const int   PAD_X       = 14;
static const int   PAD_Y       = 8;
static const int   BORDER      = 2;

// Text alignment in result rows: 0 = left, 1 = center, 2 = right
static const int   TEXT_ALIGN  = 0;

// Icons
// ICON_SIZE = 0 disables icons and keeps startup minimal.
// Set to 16/22/24/32 to enable. Icon loading uses Imlib2 when built with it.
static const int   ICON_SIZE   = 0;
static const int   ICON_GAP    = 8;

// Cursor ("" hides text cursor, 0 hides block)
static const char *CURSOR_CHAR = "_";
static const int   CURSOR_W    = 2;

// Colors (#RRGGBB or #RRGGBBAA)
static const char *COL_BG      = "#1c1c1c";
static const char *COL_FG      = "#bcbcbc";
static const char *COL_PROMPT  = "#9e9e9e";
static const char *COL_INPUT   = "#eeeeee";
static const char *COL_SEL_BG  = "#5f87af";
static const char *COL_SEL_FG  = "#eeeeee";
static const char *COL_BORDER  = "#3a3a3a";
static const char *COL_CURSOR  = "#eeeeee";

// Keybinds
static const Key keys[] = {
	{ 0,            XK_Up,         ACT_UP },
	{ 0,            XK_Down,       ACT_DOWN },
	{ ControlMask,  XK_p,          ACT_UP },
	{ ControlMask,  XK_n,          ACT_DOWN },
	{ 0,            XK_Return,     ACT_SELECT },
	{ 0,            XK_BackSpace,  ACT_BACKSPACE },
	{ ControlMask,  XK_h,          ACT_BACKSPACE },
	{ ControlMask,  XK_u,          ACT_CLEAR },
	{ 0,            XK_Escape,     ACT_EXIT },
	{ ControlMask,  XK_c,          ACT_EXIT },
};

// Mouse (Button1=left, Button2=middle, Button3=right, Button4=scroll up, Button5=scroll down)
static const Mouse mouses[] = {
	{ 0, Button1, ACT_SELECT },
	{ 0, Button4, ACT_UP },
	{ 0, Button5, ACT_DOWN },
};

// Custom Apps: { name, working directory, command, icon path }
// Directory and icon paths support "~". Icon can be PNG/JPG/XPM when Imlib2 support is available.
static const App apps[] = {
	// { "Pink Valley", "~/Downloads", "gzdoom -iwad /usr/share/games/doom/freedoom2.wad -file 'THE_PINK_VALLEY - ENG.pk3'", 0 },
	// { "Ultrakill",   "~/Games/ULTRAKILL", "wine ULTRAKILL.exe", "~/Games/ULTRAKILL/icon.jpg" },
	// { "My App",      "~/apps/myapp", "./myapp", "~/apps/myapp/icon.png" },
};

#endif
