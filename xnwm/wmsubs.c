#include "wm.h"
#include <string.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>

#include "cursors/icon.cursor"
#include "cursors/xterm.cursor"
#include "cursors/xterm_mask.cursor"

#define solid_vcount (1 + 4*2)	/* We're goin' around twice */
#define flash_vcount (1 + 4*4)	/* 4 times, if flashing! */

#ifndef lint
static char *rcsid_wmsubs_c = "$Header: wmsubs.c,v 10.3 86/02/01 16:02:10 tony Rel $";
#endif

int vcount;
XPoint solidBox[solid_vcount], flashBox[flash_vcount], *box;

int iconHeight;
Window sizeWin;
int sizeWidth, sizeHeight;
int variableWidth;
int sizeX, sizeY;		/* Where the size window is */
XImage *behindSize = NULL;	/* And what it obscures */
XContext assoc_context;

Window oldfocus;

InitializeWm()
{
	assoc_context = XUniqueContext();
	SetUpSizeWindow();
	SetUpBox();
	StoreWmCursors();

	FocusOn(root);
	oldfocus = 0;
}

SetUpSizeWindow()
{
	register int i, minwid, maxwid;
	short cwid[11];

	const char *chars = "0123456789x";
	int c = 0;
	for (; c < 11; c++) {
	    cwid[c] = XTextWidth(sizefont, &chars[c], 1);
	}

	minwid = 99999;
	maxwid = 0;
	for (i = 0; i <= 10; i++) {
	    if (cwid[i] < minwid) minwid = cwid[i];
	    else if (cwid[i] > maxwid) maxwid = cwid[i];
	}

	variableWidth = (minwid != maxwid);

	sizeWidth = 7 * maxwid + 4;
	sizeHeight = iconfont->ascent + iconfont->descent + 4;

	sizeWin = XCreateSimpleWindow(dpy, root, 0, 0,
		sizeWidth - 2, sizeHeight - 2,
		1, bgPixmap, fgPixmap);
	if (sizeWin == 0) Error("Couldn't create sizeWin in SetUpSizeWindow");

	iconHeight = iconfont->ascent + iconfont->descent + 8;
}

SetUpBox()
{
	register int i;

	if (freeze) {
	    vcount = solid_vcount;
	    i = solid_vcount - 1;
	    box = solidBox;
	} else {
	    vcount = flash_vcount;
	    i = flash_vcount - 1;
	    box = flashBox;
	}
}

StoreWmCursors()
{
    Pixmap icon_pixmap, xterm_pixmap, xterm_mask_pixmap;
    XColor fg_xcolor, bg_xcolor;
    Colormap cmap = DefaultColormap(dpy, DefaultScreen(dpy));

    fg_xcolor.pixel = BlackPixel(dpy, DefaultScreen(dpy));
    bg_xcolor.pixel = WhitePixel(dpy, DefaultScreen(dpy));
    XQueryColor(dpy, cmap, &fg_xcolor);
    XQueryColor(dpy, cmap, &bg_xcolor);

    icon_pixmap = XCreateBitmapFromData(dpy, root, (char *)icon_bits, icon_width, icon_height);
    
    iconCursor = XCreatePixmapCursor(dpy, icon_pixmap, None,
                                     &bg_xcolor, &fg_xcolor,
                                     8, 8);
    XFreePixmap(dpy, icon_pixmap);

    if (iconCursor == None) {
        Error("Couldn't store iconCursor in StoreWmCursors");
    }

    bg_xcolor.pixel = bgColor;
    fg_xcolor.pixel = fgColor;
    XQueryColor(dpy, cmap, &bg_xcolor);
    XQueryColor(dpy, cmap, &fg_xcolor);

    xterm_pixmap = XCreateBitmapFromData(dpy, root, (char *)xterm_bits, xterm_width, xterm_height);
    xterm_mask_pixmap = XCreateBitmapFromData(dpy, root, (char *)xterm_mask_bits, xterm_width, xterm_height);

    textCursor = XCreatePixmapCursor(dpy, xterm_pixmap, xterm_mask_pixmap,
                                     &bg_xcolor, &fg_xcolor,
                                     8, 8);
    XFreePixmap(dpy, xterm_pixmap);
    XFreePixmap(dpy, xterm_mask_pixmap);

    if (textCursor == None) {
        Error("Couldn't store textCursor in StoreWmCursors");
    }
}

/* ARGSUSED */

Raise(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	BEvent newbutton;
	Window neww;

	if (w == root) return;

	GetButton(&newbutton);
	if (!MatchUp(newbutton, which)) return;

	neww = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;
	if (neww != w) return;

	if (popup) UnmapPopup();

	XRaiseWindow(dpy, w);
}

/* ARGSUSED */

Lower(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	BEvent newbutton;
	Window neww;

	if (w == root) return;

	GetButton(&newbutton);
	if (!MatchUp(newbutton, which)) return;

	neww = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;
	if (neww != w) return;

	if (popup) UnmapPopup();

	XLowerWindow(dpy, w);
}

Move(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	Window subwindow;
	BEvent newbutton;
	int x, y, oldx, oldy, left, top;
	int stop = FALSE;
	Window root_return, child_return;
        int win_x, win_y;
        unsigned int mask_return;

	if (w == root) return;

	XQueryPointer(dpy, root, &root_return, &child_return, &x, &y, &win_x, &win_y, &mask_return);

	left = winfo->x;
	top = winfo->y;

	oldx = x;
	oldy = y;

	StoreBox(left, top, winfo->width + (winfo->border_width << 1) - 1,
		winfo->height + (winfo->border_width << 1) - 1);

	/* If we're willing to freeze the server, we don't flicker the box.
	   If not, we do double inverts that draw and then erase the box,
	   so we have to do them more often */

	if (freeze) XGrabServer(dpy);
	DrawBox();

	while (!stop) {
	    /* If we've moved at all, change the box and reset old x,y */

	    if (x != oldx || y != oldy) {
		if (freeze) DrawBox();		/* Erase */
		oldx = x;
		oldy = y;
		box[0].x = left;
		box[0].y = top;
		DrawBox();		/* Redraw */
	    } else if (!freeze) DrawBox();

	    /* Find the new x,y.  If there's an event, use that; otherwise
	       query the mouse */

	    if (XPending(dpy)) {
		if (!GetEvent(&newbutton)) {
		    QueryMouse(root, &x, &y, &subwindow);
		}
		else if (!MatchUp(newbutton, which)) break;
		else {
		    x = newbutton.xbutton.x;
		    y = newbutton.xbutton.y;
		    stop = TRUE;
		}
	    } else QueryMouse(root, &x, &y, &subwindow);

	    left += x - oldx;
	    top += y - oldy;
	}

	if (freeze) {
	    DrawBox();			/* Erase */
	    XUngrabServer(dpy);
	}

	if (!stop) return;

	if (popup) UnmapPopup();

	XMoveWindow(dpy, w, left, top);

	FrameFocus();	/* Fix up frame */
}

Resize(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	BEvent newbutton;
	int t;
	int baseheight, hinc, basewidth, winc;
	int x0, y0;		/* Initial x,y of mouse */
	int fixedx, fixedy;	/* x,y of fixed corner */
	int movex, movey;	/* x,y of movable corner */
	int limitx, limity;	/* limit to movement due to min window size */
	int oldx, oldy;		/* previous location of moving corner */
	int newx, newy;		/* new location of moving corner */
	int lastx, lasty;	/* previous cursor location */
	int x, y;		/* new cursor location */
	int dx, dy;		/* flags indicating movement direction */
	int width, height;	/* width & height of window */
	int usesize, stop = FALSE;
	Window subwindow;
	XSizeHints hints;
	long supplied_return;

	if (w == root) return;

	basewidth = 0;
	baseheight = 0;
	winc = 1;
	hinc = 1;

	/* Find out about window and get resizing info */

	status = XGetWMNormalHints(dpy, w, &hints, &supplied_return);
	if (status == 0) Error("Couldn't get resize hint in Resize");

	if (hints.flags & PBaseSize) {
	    basewidth = hints.base_width;
	    baseheight = hints.base_height;
	} else if (hints.flags & PMinSize) {
	    basewidth = hints.min_width;
	    baseheight = hints.min_height;
	}

	if (hints.flags & PResizeInc) {
	    winc = (hints.width_inc > 0) ? hints.width_inc : 1;
	    hinc = (hints.height_inc > 0) ? hints.height_inc : 1;
	}

	Window root_return, child_return;
        int win_x, win_y;
        unsigned int mask_return;
	XQueryPointer(dpy, root, &root_return, &child_return, &x0, &y0, &win_x, &win_y, &mask_return);

	/* Initially fixedx is left, fixedy top, movex right, and
	   movey bottom */

	fixedx = winfo->x;
	fixedy = winfo->y;
	width = winfo->width + (winfo->border_width << 1) - 1;
	height = winfo->height + (winfo->border_width << 1) - 1;
	movex = fixedx + width;
	movey = fixedy + height;

	/* We only will use a size window if the increments are large
	   enough and the current window size corresponds to the hints */

	usesize = (winc > 3 && hinc > 3 &&
	     (winfo->width - basewidth) % winc == 0 &&
	     (winfo->height - baseheight) % hinc == 0);

	if (basewidth == 0 && winc == 1 && baseheight == 0 && hinc == 1) {
	    basewidth = 1;
	    baseheight = 1;
	}

	/* movex,y are still right and bottom */

	limitx = movex - winfo->width + basewidth + winc;
	limity = movey - winfo->height + baseheight + hinc;

	basewidth += (winfo->border_width << 1) - 1;
	baseheight += (winfo->border_width << 1) - 1;

	/* Calculate the moving directions dx,dy */

	CalculateMovingEdges(&dx, &dy, x0, fixedx, movex,
		y0, fixedy, movey, winfo);

	/* Figure out which edges to move depending upon which ninth
	   the cursor is in.  Adjust fixed and move edges accordingly:

	   dx,y indicate which edges are fixed.  Values:

		dx	fixedx	movex		dy	fixedy	movey
		1,0	left	right		1,0	top	bottom
		-1	right	left		-1	bottom	top

	   A value of 0 means that both edges are fixed in that direction */

	/* If we're moving left edge, switch */

	if (dx == -1) {
	    limitx = movex - (limitx - fixedx);
	    t = fixedx; fixedx = movex; movex = t;
	    width = -width;
	}

	/* If we're moving top edge, switch */

	if (dy == -1) {
	    limity = movey - (limity - fixedy);
	    t = fixedy; fixedy = movey; movey = t;
	    height = -height;
	}

	oldx = newx = movex;
	oldy = newy = movey;
	lastx = x0;
	lasty = y0;

	StoreBox(fixedx, fixedy, width, height);

	/* If we're willing to freeze the server, we don't flicker the box.
	   If not, we do double inverts that draw and then erase the box,
	   so we have to do them more often */

	if (freeze) XGrabServer(dpy);
	DrawBox();		/* Draw box */

	if (usesize) {
	    CreateSize (dx, dy, fixedx, fixedy, winfo);
	    FillinSize ((abs(width) - basewidth) / winc,
		    (abs(height) - baseheight) / hinc);
	}

	/* Loop until a button event occurs */

	while (!stop) {
	    /* If we've moved at all, change the box, fill in the
	       size window and reset old x,y */

	    if (newx != oldx || newy != oldy) {
		if (freeze) DrawBox();		/* Erase */
		StoreBox(fixedx, fixedy, width, height);

		if (usesize) {
		    FillinSize ((abs(width) - basewidth) / winc,
			    (abs(height) - baseheight) / hinc);
		}
		oldx = newx;
		oldy = newy;
		DrawBox();		/* Redraw */
	    } else if (!freeze) DrawBox();

	    /* Find the cursor x,y -- by an event if there is one, by
	       querying if not */

	    if (XPending(dpy)) {
		if (!GetEvent(&newbutton)) {
		    QueryMouse(root, &x, &y, &subwindow);
		}
		else if (!MatchUp(newbutton, which)) break;
		else {
		    x = newbutton.xbutton.x;
		    y = newbutton.xbutton.y;
		    stop = TRUE;
		}
	    } else QueryMouse(root, &x, &y, &subwindow);

	    /* If we haven't moved since last time, skip the rest */

	    if (x == lastx && y == lasty) continue;

	    lastx = x;
	    lasty = y;

	    newx = CalculateChange(dx, x, x0, winc, limitx, movex, oldx);
	    newy = CalculateChange(dy, y, y0, hinc, limity, movey, oldy);
	    width += newx - oldx;
	    height += newy - oldy;
	}

	if (freeze) {
	    DrawBox();			/* Erase */
	    XUngrabServer(dpy);
	}

	if (!stop) {
	    if (usesize) DestroySize();
	    return;
	}


	if (newx == movex && newy == movey) {		/* i.e. no change */
	    if (usesize) DestroySize();
	    XRaiseWindow(dpy, w);
	} else {

	    /* Re-exchange things so that fixedx,y is the left top */

	    if (newx < fixedx) {
	        t = fixedx; fixedx = newx; newx = t;
	    }
	    if (newy < fixedy) {
		t = fixedy; fixedy = newy; newy = t;
	    }

	    /* Calculate new width and height. */

	    width = newx - fixedx + 1 - (winfo->border_width << 1);
	    height = newy - fixedy + 1 - (winfo->border_width << 1);

	    if (usesize) DestroySize();

	    if (popup) UnmapPopup();

	    XMoveResizeWindow(dpy, w, fixedx, fixedy, width, height);
	    FrameFocus();
	}
}

CalculateMovingEdges(dx, dy, x0, fixedx, movex, y0, fixedy, movey, winfo)
	int *dx, *dy, x0, fixedx, movex, y0, fixedy, movey;
	XWindowAttributes *winfo;
{
	int xthird, ythird;

	*dx = *dy = 1;

	/* If we're closer to the left than to the right, switch */

	if (x0 - fixedx < movex - x0) *dx = -1;

	/* If we're closer to the top than the bottom, switch */

	if (y0 - fixedy < movey - y0) *dy = -1;

	/* Now, watch closely!  We take the offset from the point to the
	   left edge, multiply by 3 and divide by the width.  This gives
	   a value of 0, 1, or 2 depending if the point is in the left,
	   middle, or right thirds.  Do the same for y.  Add them together.
	   If the result is odd, the point must be in one of the edge ninths,
	   rather than a corner ninth or the middle ninth.  Figure out
	   which one and set dx,y accordingly. (gag) */

	if (winfo->width > 2 && winfo->height > 2) {
	    xthird = ((x0 - winfo->x - winfo->border_width) * 3) / winfo->width;
	    ythird = ((y0 - winfo->y - winfo->border_width) * 3) / winfo->height;

	    if ((xthird + ythird) & 1) {
		if (xthird & 1) *dx = 0;
		else *dy = 0;
	    }
	}
}

FillinSize(hsize, vsize)
	register int hsize, vsize;
{
	static char sizeText[7] = {'0', '0', '0', 'x', '0', '0', '0'};

	sizeText[0] = vsize / 100 + '0';
	sizeText[1] = (vsize / 10) % 10 + '0';
	sizeText[2] = vsize % 10 + '0';
	sizeText[4] = hsize / 100 + '0';
	sizeText[5] = (hsize / 10) % 10 + '0';
	sizeText[6] = hsize % 10 + '0';
	if (variableWidth) XClearWindow(dpy, sizeWin);
	XGCValues gcv;
	GC gc;

	gcv.font = sizefont->fid;
	gcv.foreground = fgColor;
	gcv.background = bgColor;

	gc = XCreateGC(dpy, sizeWin, GCFont | GCForeground | GCBackground, &gcv);

	XDrawImageString(dpy, sizeWin, gc, 1, 1 + sizefont->ascent, sizeText, 7);

	XFreeGC(dpy, gc);
}

CreateSize(dx, dy, fixedx, fixedy, winfo)
	int dx, dy, fixedx, fixedy;
	XWindowAttributes *winfo;
{
	int px, py;			/* Size x, y */

	/* If a corner is being moved, put the size window in the opposite
	   corner.  If an edge, put in middle of opposite edge. */

	if (dx > 0) px = fixedx + winfo->border_width;
	else if (dx < 0) px = fixedx - sizeWidth - winfo->border_width + 1;
	else px = winfo->x + winfo->border_width +
		(winfo->width - sizeWidth) / 2;

	if (dy > 0) py = fixedy + winfo->border_width;
	else if (dy < 0) py = fixedy - sizeHeight - winfo->border_width + 1;
	else py = winfo->y + winfo->border_width +
		(winfo->height - sizeHeight) / 2;

	if (freeze) {
	    sizeX = px;
	    sizeY = py;
	    behindSize = XGetImage(dpy, root, px, py, sizeWidth, sizeHeight, AllPlanes, ZPixmap);
	    /* Ok to return NULL; this means it wasn't on the screen */
	}

	XMoveWindow(dpy, sizeWin, px, py);
	XMapWindow(dpy, sizeWin);
}

DestroySize()
{
	if (behindSize != NULL) {
	    XUnmapWindow(dpy, sizeWin);
	    XPutImage(dpy, root, DefaultGC(dpy, DefaultScreen(dpy)), behindSize,
                  0, 0, sizeX, sizeY, sizeWidth, sizeHeight);
	    XDestroyImage(behindSize);
	    behindSize = NULL;
	} else XUnmapWindow(dpy, sizeWin);
}

int CalculateChange(direction, new, orig, inc, limit, origedge, oldedge)
	int direction, new, orig, inc, limit, origedge, oldedge;
{
	register int d, newedge;

	if (direction) {		/* If we're changing this way */

	    /* Calculate the change in cursor position in inc units */

	    d = abs(new - orig) + (inc >> 1);;
	    d = (d / inc) * inc;

	    /* Adjust the new position and check against the limit */

	    if (new < orig) {
		newedge = origedge - d;
		if (direction > 0 && newedge < limit) newedge = limit;
	    } else {
		newedge = origedge + d;
		if (direction < 0 && newedge > limit) newedge = limit;
	    }
	} else newedge = oldedge;

	return(newedge);
}

/* ARGSUSED */

Iconify(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	int x, y;
	BEvent newbutton;
	int width, height;
	char *iconName;
	XWindowAttributes iconInfo;
	Window icon = 0;
	int downx, downy;

	if (w == root) return;

	/* First change the cursor into the icon cursor */

	status = XGrabPointer(dpy, root, False, ButtonPressMask | ButtonReleaseMask,
                      GrabModeAsync, GrabModeAsync, None, iconCursor, CurrentTime);
	if (status != GrabSuccess) Error("Couldn't grab mouse in Iconify");

	/* Then wait for the upbutton; if it doesn't occur abort */

	GetButton(&newbutton);
	if (!MatchUp(newbutton, which)) return;
	x = newbutton.xbutton.x;
	y = newbutton.xbutton.y;

	/* See if it already has an associated icon window;
	   if not, figure out the size */

	XWMHints *wmhints = XGetWMHints(dpy, w);
	XPointer owner;
	if (wmhints != NULL && (wmhints->flags & IconWindowHint) &&
	wmhints->icon_window != None &&
	XFindContext(dpy, wmhints->icon_window, assoc_context, &owner) == 0 &&
	(Window)owner == w) {
	    icon = wmhints->icon_window;
	}
	if (icon == None) {
	    height = iconHeight;

	    /* Now get the name of the window */

	    status = XFetchName(dpy, w, &iconName);
	    if (status == 0) Error("Couldn't fetch name in Iconify");

	    width = XTextWidth(iconfont, iconName, strlen(iconName));
	    if (width == 0) width = height;
	    else width += 8;

	} else {
	    XGetWindowAttributes(dpy, icon, &iconInfo);
	    height = iconInfo.height;
	    width = iconInfo.width;

	    downx = newbutton.xbutton.x;
	    downy = newbutton.xbutton.y;
	}
	XFree(wmhints);

	/* Center the icon on the new cursor position */

	x -= width >> 1 + 1;
	if (x < 0) x = 0;
	if (x + width + 2 > screen_width) x = screen_width - width - 2;

	y -= height >> 1 + 1;
	if (y < 0) y = 0;
	if (y + height + 2 > screen_height) y = screen_height - height - 2;

	/* Open the icon, give it a text cursor, choose key events, and
	   map it */

	if (icon == 0) {
	    icon = XCreateSimpleWindow(dpy, root, x, y, width, height,
		    1, fgPixmap, gray);
	    if (icon == 0) Error("Couldn't create icon in Iconify");
	    XSelectInput(dpy, icon, KeyPress|ExposureMask|StructureNotifyMask);
	    XDefineCursor(dpy, icon, textCursor);
	    XWMHints *wmhints = XGetWMHints(dpy, w);
	    if (!wmhints) {
	        wmhints = XAllocWMHints();
	    }
	    if (wmhints) {
	        wmhints->flags |= IconWindowHint;
	        wmhints->icon_window = icon;
	        XSetWMHints(dpy, w, wmhints);
	        XFree(wmhints);
	    }
	} else {
	    if (abs(newbutton.xbutton.x - downx) > iconifyDelta ||
		    abs(newbutton.xbutton.y - downy) > iconifyDelta) {
		XMoveWindow(dpy, icon, x, y);
	    }
	}

	if (popup) UnmapPopup();

	XSaveContext(dpy, icon, assoc_context, (XPointer)w);
	XMapWindow(dpy, icon);
	XUnmapWindow(dpy, w);
	
	/* If the iconified window was the focus, change to the background */

	if (focus == w) FocusOn(root);
	FrameFocus();
}

/* ARGSUSED */

Deiconify(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	BEvent newbutton;
	Window neww;
	Window main_win;
	XPointer data;

	if (w == root) return;

	GetButton(&newbutton);

	if (!MatchUp(newbutton, which)) return;

	neww = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;
	if (neww != w) return;

	if (popup) UnmapPopup();

	if (XFindContext(dpy, w, assoc_context, &data) != 0) return;
	main_win = (Window)data;

	XUnmapWindow(dpy, w);
	XMapWindow(dpy, main_win);

	/* If icon was the focus, change to the window itself */

	if (focus == w) FocusOn(main_win);
	FrameFocus();
}

/* ARGSUSED */

Select(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	BEvent newbutton;
	Window neww;

	GetButton(&newbutton);
	if (!MatchUp(newbutton, which)) return;

	neww = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;
	if (neww == 0) neww = root;
	if (neww != w) return;

	/* See if the current focus is an icon.  If not, set oldfocus
	   so we can go back to it if we want to */

	XWMHints *hints = XGetWMHints(dpy, focus);
	Bool is_icon = False;

	if (hints != NULL) {
	    if ((hints->flags & StateHint) && hints->initial_state == IconicState) {
	        is_icon = True;
	    }
	    XFree(hints);
	}

	if (!is_icon) oldfocus = focus;

	if (popup) UnmapPopup();

	FocusOn(w);
	FrameFocus();		/* Now frame the focus window */
	XRaiseWindow(dpy, focus);
}

FocusOn(w)
	Window w;
{
	focus = w;
	QueryWindow(focus, &focusInfo);
	XSetInputFocus(dpy, focus, RevertToPointerRoot, CurrentTime);
}

FrameFocus()
{
	if (frameWidth == 0) return;	/* Nothing to do */

	/* Remove the frame from around any old focus window first */

	XClearWindow(dpy, root);

	if (focus == root) return;
	QueryWindow(focus, &focusInfo);	/* Refresh it */

	/* Undo the default clipmode for the base window */
	XGCValues gcv;
	gcv.subwindow_mode = IncludeInferiors;
	GC frameGC = XCreateGC(dpy, root, GCSubwindowMode, &gcv);	
	XSetSubwindowMode(dpy, frameGC, ClipByChildren);

	XSetForeground(dpy, frameGC, fgColor);
	XFillRectangle(dpy, root, frameGC,
	               focusInfo.x - frameWidth,
	               focusInfo.y - frameWidth,
	               focusInfo.width + 2 * (focusInfo.border_width + frameWidth),
	               focusInfo.height + 2 * (focusInfo.border_width + frameWidth));

	XSetSubwindowMode(dpy, frameGC, IncludeInferiors);
	XFreeGC(dpy, frameGC);
}

/* ARGSUSED */

Circulate(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	if (popup) UnmapPopup();

	XCirculateSubwindowsUp(dpy, root);
}

EditIconName(be, name)
        XKeyPressedEvent *be;
	register char *name;
{
	Window w = be->window;
	short charcode = be->keycode;
	register int nameLen, c;
	int x0, y0, size;
	XWindowAttributes winfo;
	int nbytes;
	register int i;

	char string[32];
        KeySym keysym;
        nbytes = XLookupString(be, string, sizeof(string) - 1, &keysym, NULL);
	nameLen = (name == NULL) ? 0 : strlen(name);

	for (i = 0; i < nbytes; i++) {
		c = string[i];

	
		if (c == '\177') {	/* a 'delete' */
		    if (nameLen > 0)
		       name[--nameLen] = '\0';
			 /* control-u if you can't read ascii */
		} else if (c == '\025') {
		    if (nameLen > 0) {
			*name = '\0';
			nameLen = 0;
		    }

		} else if (c == '\r') {		/* return means reset focus */
		    FocusOn(oldfocus ? oldfocus : root);
		    oldfocus = 0;
		    FrameFocus();

		} else if (c <= 0)
		    ;	/* unknown character, ignore it */

		/* Else append the letter to the name */

		else {
		    if (name == NULL)
		    	name = (char *) malloc (nameLen + 2);
		    else
		    	name = (char *) realloc(name, nameLen + 2);
		    if (name == NULL) {
			errno = ENOMEM;
			perror("newwm:");
		    }
		    name[nameLen] = c;
		    name[++nameLen] = '\0';
		}
	}

	QueryWindow(w, &winfo);
	x0 = winfo.x;
	y0 = winfo.y;

	size = XTextWidth(iconfont, name, strlen(name));

	/* Make sure icon is entirely on screen */

	if (x0 < 0) x0 = 0;
	else if (x0 + size + 10 > screen_width) {
	    x0 = screen_width - size - 10;
	}

	if (y0 < 0) y0 = 0;
	else if (y0 + iconHeight + 2 > screen_height) {
	    y0 = screen_height - iconHeight - 2;
	}

	XMoveResizeWindow(dpy, w, x0, y0, size + 8, iconHeight);
	XWarpPointer(dpy, None, w, 0, 0, 0, 0, (size+8) >> 1, iconHeight >> 1);
	FrameFocus();		/* Redraw frame */
	XPointer data;
	if (XFindContext(dpy, w, assoc_context, &data) == 0)
	    XSetIconName(dpy, (Window)data, name);
	free(name);

	/* Don't redraw the text yet; the expose event will cause that */
}

StoreBox (x, y, w, h)
	int x, y, w, h;
{
	box[0].x = x;		box[0].y = y;
	box[1].x = w+2;		box[1].y = 0;
	box[2].x = 0;		box[2].y = h+2;
	box[3].x = -(w+2);	box[3].y = 0;
	box[4].x = 0;		box[4].y = -(h+1);
	box[5].x = w+1;		box[5].y = 0;
	box[6].x = 0;		box[6].y = h;
	box[7].x = -w;		box[7].y = 0;
	box[8].x = 0;		box[8].y = -(h-1);

	if (!freeze) {
	    box[9].x = 0;	box[9].y = h-1;
	    box[10].x = w;	box[10].y = 0;
	    box[11].x = 0;	box[11].y = -h;
	    box[12].x = -(w+1);	box[12].y = 0;
	    box[13].x = 0;	box[13].y = h+1;
	    box[14].x = w+2;	box[14].y = 0;
	    box[15].x = 0;	box[15].y = -(h+2);
	    box[16].x = -(w+2);	box[16].y = 0;
	}
}

DrawBox()
{
	XGCValues gcv;
	GC box_gc;
	unsigned int wp = WhitePixel(dpy, DefaultScreen(dpy));
	unsigned int bp = BlackPixel(dpy, DefaultScreen(dpy));

	gcv.function = GXxor;
	gcv.foreground = wp ^ bp;
	gcv.line_width = 0;
	gcv.line_style = LineSolid;
	gcv.subwindow_mode = IncludeInferiors;

	box_gc = XCreateGC(
	    dpy, root,
	    GCFunction | GCForeground | GCLineWidth | GCLineStyle | GCSubwindowMode,
	    &gcv
	);
	XDrawLines(dpy, root, box_gc, box, vcount, CoordModePrevious);
	XFreeGC(dpy, box_gc);
}

QueryMouse (w, x, y, subw)
	Window w;
	Window *subw;
	int *x, *y;
{
	Window root;
        int root_x, root_y;
        unsigned int mask;

        /* Assumes 'dpy' is your global Display * variable */
        status = XQueryPointer(dpy, w, &root, subw, &root_x, &root_y, x, y, &mask);
        if (status == False) Error("Couldn't query mouse in QueryMouse");
}

QueryWindow (w, info)
	Window w;
	XWindowAttributes *info;
{
	status = XGetWindowAttributes(dpy, w, info);
        if (status == 0) Error("Couldn't query window in QueryWindow");
}
