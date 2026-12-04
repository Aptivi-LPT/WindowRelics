/* $Header: globals.c,v 10.2 86/02/01 16:01:58 tony Rel $ */
#include <X11/Xlib.h>

Cursor iconCursor, wmCursor, textCursor;
int mask;
int frameWidth;
XFontStruct *iconfont, *menufont, *sizefont;
int screen_width, screen_height;
Pixmap gray;
Window focus;
XWindowAttributes focusInfo;
Status status;
int freeze;
int popup;
int bgColor, fgColor;
Pixmap bgPixmap, fgPixmap;
int cursorFunc;
int iconifyDelta;
Display *dpy;
int screen;
Window root;
