

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	LowerIconify - This subroutine implements window lowering and
 *	iconifing for the X Window System window manager (xwm).
 *
 *	File:		LowerIconify.c
 *	Modified:	ADF	29-May-85	Converted to X version 8.0
 */

#include "xwm.h"
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#define DRAG_EVENTS (ButtonPressMask | ButtonReleaseMask | PointerMotionMask)

/* Our icons carry StateHint/IconicState; icon_window points to the client. */
static int IsIcon(Window w)
{
    XWMHints *h = XGetWMHints(dpy, w);
    int result = h != NULL &&
        (h->flags & StateHint) && h->initial_state == IconicState &&
        (h->flags & IconWindowHint);

    if (h) XFree(h);
    return result;
}

static int Clamp(int v, int limit)
{
    if (v > limit) v = limit;
    return v < 0 ? 0 : v;
}

/* Create an icon for window, and link the two in both directions. */
static Window MakeIcon(Window window)
{
    XWMHints *hints, back;
    Window icon;
    char *name = NULL;
    const char *label;
    int w, h;

    if (!XFetchName(dpy, window, &name))
        name = NULL;
    label = (name && *name) ? name : "???";

    h = IFontInfo->ascent + IFontInfo->descent + (IPadding << 1);
    w = XTextWidth(IFontInfo, label, strlen(label)) + (IPadding << 1);

    icon = XCreateSimpleWindow(dpy, root, 0, 0, w, h, IBorderWidth,
                               IBorder, WhitePixel(dpy, screen));
    XSetWindowBackgroundPixmap(dpy, icon, IBackground);
    XDefineCursor(dpy, icon, TextCursor);
    XSelectInput(dpy, icon, KeyPressMask | ExposureMask);
    XSetIconName(dpy, icon, label);     /* GetButton draws this */
    if (name) XFree(name);

    back.flags = StateHint | IconWindowHint;
    back.initial_state = IconicState;
    back.icon_window = window;
    XSetWMHints(dpy, icon, &back);

    /* add to the client's hints without discarding the others */
    hints = XGetWMHints(dpy, window);
    if (hints == NULL)
        hints = XAllocWMHints();
    if (hints != NULL) {
        hints->flags |= IconWindowHint;
        hints->icon_window = icon;
        XSetWMHints(dpy, window, hints);
        XFree(hints);
    }
    return icon;
}

int LowerIconify(Window window, int x, int y)
{
    XWindowAttributes icon_info;
    XWMHints *hints;
    XEvent ev;
    Window icon = None;
    int is_icon = IsIcon(window);
    int iconifying = 0;
    int w, h;

    XChangeActivePointerGrab(dpy, DRAG_EVENTS, DotCursor, CurrentTime);

    for (;;) {
        XMaskEvent(dpy, DRAG_EVENTS, &ev);
        if (ev.type != MotionNotify)
            break;
        if (!is_icon && !iconifying &&
            (abs(ev.xmotion.x_root - x) > Delta ||
             abs(ev.xmotion.y_root - y) > Delta)) {
            iconifying = 1;
            XChangeActivePointerGrab(dpy, DRAG_EVENTS, IconCursor, CurrentTime);
        }
    }

    if (ev.type != ButtonRelease || ev.xbutton.button != Button1)
        return 0;                       /* another button: abort */

    if (!iconifying) {
        XLowerWindow(dpy, window);
        return 1;
    }

    hints = XGetWMHints(dpy, window);
    if (hints != NULL) {
        if (hints->flags & IconWindowHint)
            icon = hints->icon_window;
        XFree(hints);
    }
    if (icon == None)
        icon = MakeIcon(window);

    if (!XGetWindowAttributes(dpy, icon, &icon_info))
        return 0;
    w = icon_info.width + 2 * icon_info.border_width;
    h = icon_info.height + 2 * icon_info.border_width;

    /* center the icon on the release point, keeping it on screen */
    XMoveWindow(dpy, icon,
                Clamp(ev.xbutton.x_root - w / 2, ScreenWidth - w),
                Clamp(ev.xbutton.y_root - h / 2, ScreenHeight - h));
    XMapRaised(dpy, icon);
    XUnmapWindow(dpy, window);
    XFlush(dpy);
    return 1;
}
