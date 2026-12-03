

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	Change - This subroutine implements window size manipulation
 *	for the X Window System window manager (xwm).
 *
 */

#ifndef lint
static char *rcsid_Change_c = "$Header: Change.c,v 10.3 86/02/01 16:09:10 tony Rel $";
#endif

#include "xwm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#define DRAG_EVENTS (ButtonPressMask | ButtonReleaseMask | PointerMotionMask)

static void DrawOutline(GC gc, int x, int y, int w, int h)
{
    int i;

    XDrawRectangle(dpy, root, gc, x, y, w - 1, h - 1);
    if (!Grid) return;
    for (i = 1; i < 3; i++) {
        XDrawLine(dpy, root, gc, x + i * w / 3, y, x + i * w / 3, y + h - 1);
        XDrawLine(dpy, root, gc, x, y + i * h / 3, x + w - 1, y + i * h / 3);
    }
}

/* Show the size in resize units (for example, columns x rows). */
static void ShowSize(GC gc, int cols, int rows)
{
    char text[32];

    snprintf(text, sizeof(text), "%03dx%03d", cols, rows);
    XSetFont(dpy, gc, PFontInfo->fid);
    XDrawImageString(dpy, Pop, gc, PPadding, PPadding + PFontInfo->ascent,
                     text, strlen(text));
}

/* Round size to base + n * inc, no smaller than min. */
static int Snap(int size, int base, int inc, int min_size)
{
    if (size < min_size) size = min_size;
    size = base + ((size - base + inc / 2) / inc) * inc;
    while (size < min_size) size += inc;
    return size;
}

int Change(Window window, int x0, int y0)
{
    XWindowAttributes wa;
    XWMHints *wm_hints;
    XSizeHints hints;
    XGCValues gcv;
    XEvent ev;
    GC gc, text_gc;
    Window client = None;
    Cursor cursor;
    long supplied;
    int base_w = 0, base_h = 0, min_w = 1, min_h = 1, inc_w = 1, inc_h = 1;
    int bw2, col, row, dx, dy, changing = 0, show;
    int x, y, w, h, nx = 0, ny = 0, nw = 0, nh = 0;

    if (!XGetWindowAttributes(dpy, window, &wa))
        return 0;

    /* Is this one of our icons? */
    wm_hints = XGetWMHints(dpy, window);
    if (wm_hints != NULL) {
        if ((wm_hints->flags & StateHint) &&
            wm_hints->initial_state == IconicState &&
            (wm_hints->flags & IconWindowHint))
            client = wm_hints->icon_window;
        XFree(wm_hints);
    }
    if (client != None) {
        do {
            XMaskEvent(dpy, DRAG_EVENTS, &ev);
        } while (ev.type == MotionNotify);
        if (ev.type != ButtonRelease || ev.xbutton.button != Button2)
            return 0;
        XMapRaised(dpy, client);
        XUnmapWindow(dpy, window);
        XFlush(dpy);
        return 1;
    }

    if (XGetWMNormalHints(dpy, window, &hints, &supplied)) {
        if (hints.flags & PMinSize) {
            base_w = min_w = hints.min_width;
            base_h = min_h = hints.min_height;
        }
        if (hints.flags & PBaseSize) {
            base_w = hints.base_width;
            base_h = hints.base_height;
            if (!(hints.flags & PMinSize)) {
                min_w = base_w;
                min_h = base_h;
            }
        }
        if (hints.flags & PResizeInc) {
            inc_w = hints.width_inc;
            inc_h = hints.height_inc;
        }
    }
    if (min_w < 1) min_w = 1;
    if (min_h < 1) min_h = 1;
    if (inc_w < 1) inc_w = 1;
    if (inc_h < 1) inc_h = 1;
    show = inc_w > 3 && inc_h > 3;

    /* Which third of the window was clicked decides which edges move. */
    bw2 = 2 * wa.border_width;
    col = (x0 - wa.x) * 3 / (wa.width + bw2);
    row = (y0 - wa.y) * 3 / (wa.height + bw2);
    dx = (x0 - wa.x < (wa.width + bw2) / 2) ? -1 : 1;
    dy = (y0 - wa.y < (wa.height + bw2) / 2) ? -1 : 1;
    if ((col + row) & 1) {              /* middle of a side */
        if (col == 1) dx = 0;
        else dy = 0;
    }

    if (dx < 0)
        cursor = dy < 0 ? ULAngleCursor : dy > 0 ? LLAngleCursor : LeftTeeCursor;
    else if (dx > 0)
        cursor = dy < 0 ? URAngleCursor : dy > 0 ? LRAngleCursor : RightTeeCursor;
    else
        cursor = dy < 0 ? TopTeeCursor : BottomTeeCursor;
    XChangeActivePointerGrab(dpy, DRAG_EVENTS, cursor, CurrentTime);

    gcv.function = GXxor;
    gcv.foreground = BlackPixel(dpy, screen) ^ WhitePixel(dpy, screen);
    gcv.subwindow_mode = IncludeInferiors;
    gc = XCreateGC(dpy, root, GCFunction | GCForeground | GCSubwindowMode, &gcv);
    gcv.foreground = PTextForground;
    gcv.background = PTextBackground;
    text_gc = XCreateGC(dpy, Pop, GCForeground | GCBackground, &gcv);

    for (;;) {
        XMaskEvent(dpy, DRAG_EVENTS, &ev);
        if (ev.type != MotionNotify)
            break;

        x = ev.xmotion.x_root;
        y = ev.xmotion.y_root;
        if (!changing && abs(x - x0) <= Delta && abs(y - y0) <= Delta)
            continue;

        if (changing) {
            DrawOutline(gc, nx, ny, nw + bw2, nh + bw2);        /* erase */
        } else {
            changing = 1;
            if (show) {
                XMoveWindow(dpy, Pop, wa.x, wa.y);
                XMapRaised(dpy, Pop);
            }
            XGrabServer(dpy);
        }

        /* the dragged edge follows the pointer; the other stays put */
        w = wa.width;
        h = wa.height;
        if (dx > 0) w = x - wa.x - bw2 + 1;
        if (dx < 0) w = wa.x + wa.width - x;
        if (dy > 0) h = y - wa.y - bw2 + 1;
        if (dy < 0) h = wa.y + wa.height - y;
        nw = dx ? Snap(w, base_w, inc_w, min_w) : wa.width;
        nh = dy ? Snap(h, base_h, inc_h, min_h) : wa.height;
        nx = dx < 0 ? wa.x + wa.width - nw : wa.x;
        ny = dy < 0 ? wa.y + wa.height - nh : wa.y;

        if (show)
            ShowSize(text_gc, (nw - base_w) / inc_w, (nh - base_h) / inc_h);
        DrawOutline(gc, nx, ny, nw + bw2, nh + bw2);
    }

    if (changing) {
        DrawOutline(gc, nx, ny, nw + bw2, nh + bw2);            /* erase */
        XUngrabServer(dpy);
        XUnmapWindow(dpy, Pop);
        if (ev.type == ButtonRelease && ev.xbutton.button == Button2)
            XMoveResizeWindow(dpy, window, nx, ny, nw, nh);
        else
            changing = 0;                                       /* aborted */
    }

    XFreeGC(dpy, gc);
    XFreeGC(dpy, text_gc);
    XFlush(dpy);
    return changing;
}





