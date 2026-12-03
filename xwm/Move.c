

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	Move - Window movement subroutine for the X Window System window
 *	manager (xwm).
 *
 *	File:		Move.c
 */
#ifndef lint
static char *rcsid_Move_c = "$Header: Move.c,v 10.3 86/02/01 16:09:58 tony Rel $";
#endif

#include "xwm.h"
#include <X11/Xlib.h>
#include <stdlib.h>

#define MOVE_EVENTS (ButtonPressMask | ButtonReleaseMask | PointerMotionMask)

/* XOR outline: drawing it a second time at the same place erases it. */
static void DrawOutline(GC gc, int x, int y, int w, int h)
{
    int i;

    XDrawRectangle(dpy, root, gc, x, y, w, h);
    if (!Grid) return;
    for (i = 1; i < 3; i++) {
        XDrawLine(dpy, root, gc, x + i * w / 3, y, x + i * w / 3, y + h);
        XDrawLine(dpy, root, gc, x, y + i * h / 3, x + w, y + i * h / 3);
    }
}

int Move(Window window, int x, int y)
{
    XWindowAttributes wa;
    XGCValues gcv;
    XEvent ev;
    GC gc;
    int w, h, ulx, uly, dx, dy;
    int moving = 0;

    if (!XGetWindowAttributes(dpy, window, &wa))
        return 0;

    ulx = wa.x;
    uly = wa.y;
    w = wa.width + 2 * wa.border_width - 1;
    h = wa.height + 2 * wa.border_width - 1;

    gcv.function = GXxor;
    gcv.foreground = BlackPixel(dpy, DefaultScreen(dpy)) ^
                     WhitePixel(dpy, DefaultScreen(dpy));
    gcv.subwindow_mode = IncludeInferiors;
    gc = XCreateGC(dpy, root, GCFunction | GCForeground | GCSubwindowMode, &gcv);

    /* The passive button grab is active: just change its cursor and events. */
    XChangeActivePointerGrab(dpy, MOVE_EVENTS, CircleCursor, CurrentTime);

    for (;;) {
        XMaskEvent(dpy, MOVE_EVENTS, &ev);

        if (ev.type != MotionNotify)
            break;              /* release, or another button (abort) */

        dx = ev.xmotion.x_root - x;
        dy = ev.xmotion.y_root - y;

        if (!moving) {
            if (abs(dx) <= Delta && abs(dy) <= Delta)
                continue;
            moving = 1;
            XChangeActivePointerGrab(dpy, MOVE_EVENTS, ArrowCrossCursor, CurrentTime);
            XGrabServer(dpy);   /* stop others painting over the outline */
        } else {
            DrawOutline(gc, ulx, uly, w, h);    /* erase old */
        }

        ulx = wa.x + dx;
        uly = wa.y + dy;
        DrawOutline(gc, ulx, uly, w, h);
    }

    if (moving) {
        DrawOutline(gc, ulx, uly, w, h);        /* erase */
        XUngrabServer(dpy);
    }

    if (ev.type == ButtonRelease && ev.xbutton.button == Button3) {
        if (moving)
            XMoveWindow(dpy, window, ulx, uly);
        else
            XRaiseWindow(dpy, window);
    }

    XFreeGC(dpy, gc);
    XFlush(dpy);
    return 1;
}