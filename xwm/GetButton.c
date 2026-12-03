

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	GetButton - This subroutine is used by the X Window Manager (xwm)
 *	to acquire button events.  It waits for a button event to occur
 *	and handles all event traffic in the interim.
 *
 *	File:		GetButton.c
 */
#ifndef lint
static char *rcsid_GetButton_c = "$Header: GetButton.c,v 10.5 86/02/01 16:09:26 tony Rel $";
#endif

#include "xwm.h"
#include <string.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

Bool GetButton(XEvent *event)
{
    XWindowAttributes icon_info;
    Window icon;
    char *name = NULL, *icon_str;
    char kbd_str[64];
    int len, nbytes, i, icon_x, icon_y, icon_w, icon_h;
    Bool name_changed = FALSE;

    XNextEvent(dpy, event);

    switch (event->type) {
    case ButtonPress:
        return event->xbutton.window == root;
    case UnmapNotify:
        if (event->xunmap.window != root)
            XDestroyWindow(dpy, event->xunmap.window);
        return FALSE;
    case Expose:
        if (event->xexpose.count != 0) return FALSE;
        icon = event->xexpose.window;
        break;
    case KeyPress:
        icon = event->xkey.window;
        break;
    default:
        return FALSE;
    }

    if (icon == root || !XGetWindowAttributes(dpy, icon, &icon_info))
        return FALSE;
    if (!XGetIconName(dpy, icon, &name))
        name = NULL;
    len = name ? strlen(name) : 0;

    if (event->type == Expose) {
        XClearWindow(dpy, icon);
        if (len > 0) {
            XGCValues gcv;
            gcv.foreground = ITextForground;
            gcv.background = ITextBackground;
            gcv.font = IFontInfo->fid;
            GC gc = XCreateGC(dpy, icon, GCForeground | GCBackground | GCFont, &gcv);
            XDrawImageString(dpy, icon, gc, IPadding,
                             IPadding + IFontInfo->ascent, name, len);
            XFreeGC(dpy, gc);
        }
        if (name) XFree(name);
        return FALSE;
    }

    nbytes = XLookupString(&event->xkey, kbd_str, sizeof(kbd_str), NULL, NULL);

    /* private copy with room for everything this key can add */
    icon_str = malloc(len + sizeof(kbd_str) + 1);
    if (icon_str == NULL) {
        errno = ENOMEM;
        Error("GetButton -> out of memory.");
    }
    if (len) memcpy(icon_str, name, len);
    if (name) XFree(name);

    for (i = 0; i < nbytes; i++) {
        unsigned char c = kbd_str[i];
        if (c == '\177') {                  /* DELETE */
            if (len > 0) { len--; name_changed = TRUE; }
        } else if (c == '\025') {           /* CTRL-U */
            if (len > 0) { len = 0; name_changed = TRUE; }
        } else if (c >= IFontInfo->min_char_or_byte2 &&
                   c <= IFontInfo->max_char_or_byte2) {
            icon_str[len++] = c;
            name_changed = TRUE;
        }
    }
    icon_str[len] = '\0';

    if (name_changed) {
        XSetIconName(dpy, icon, icon_str);

        icon_h = IFontInfo->ascent + IFontInfo->descent + (IPadding << 1);
        icon_w = XTextWidth(IFontInfo, icon_str, len);
        icon_w = icon_w ? icon_w + (IPadding << 1) : icon_h;

        icon_x = icon_info.x < 0 ? 0 : icon_info.x;
        icon_y = icon_info.y < 0 ? 0 : icon_info.y;
        if (icon_x - 1 + icon_w + (IBorderWidth << 1) > ScreenWidth)
            icon_x = ScreenWidth - icon_w - (IBorderWidth << 1) + 1;
        if (icon_y - 1 + icon_h + (IBorderWidth << 1) > ScreenHeight)
            icon_y = ScreenHeight - icon_h - (IBorderWidth << 1) + 1;

        XMoveResizeWindow(dpy, icon, icon_x, icon_y, icon_w, icon_h);
        XWarpPointer(dpy, None, icon, 0, 0, 0, 0, icon_w >> 1, icon_h >> 1);
    }

    free(icon_str);
    return FALSE;
}