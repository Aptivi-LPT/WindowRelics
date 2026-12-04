/* $Header: wm.h,v 10.3 86/02/01 16:02:05 tony Rel $ */
#include <errno.h>
#include <X11/Xlib.h>
#include <stdio.h>
#include <sys/types.h>

#define TRUE 1
#define FALSE 0

typedef union {
       int type;
       XKeyEvent xkey;
       XButtonEvent xbutton;
} BEvent;

#define MatchUp(e,w) ((e).type == ButtonRelease && (e).xbutton.button == (w))
#define MatchDown(e,w) ((e).type == ButtonPress && (e).xbutton.button == (w))

#include "extern.h"
