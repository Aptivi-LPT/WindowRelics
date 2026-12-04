#include "wm.h"
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>

#ifndef lint
static char *rcsid_wmsubs_c = "$Header: xnwm.c,v 10.6 86/11/19 19:31:32 jg Rel $";
#endif

#define default_frame_width 5
#define default_mask Mod1Mask
#define default_menu_font "8x13"
#define default_size_font "8x13"
#define default_icon_font "8x13"
#define default_iconify_delta 5
#define default_menu_x 0
#define default_menu_y 0

/* Default button assignments; the numbers are indices into the
   menuOp array */

#define default_left 0
#define default_middle 1
#define default_right 2
#define unassigned_button -1
#define popup_button -2

/* Convert 0,1,2 into XRight(Middle,Left)Mask */
#define Button(i) (1 << (8 + (i)))

#include "wm.cursor"

#include "buttons.raster"
Pixmap buttonPixmap[3];

Window menu;
typedef int (*ptrToFunc) ();
int Raise(), Lower(), Move(), Resize(), IconifyOrDeIconify(),
	Select(), Circulate(), Assign(), Unassigned();
char *label[] = {"Select", "Raise", "Move", "(De)Iconify",
	"Lower", "Resize", "Circulate", "Assign", ""};
ptrToFunc menuOp[] = {Select, Raise, Move, IconifyOrDeIconify,
	Lower, Resize, Circulate, Assign};
int needsWindow[] = {TRUE, TRUE, TRUE, TRUE,
	TRUE, TRUE, FALSE, TRUE};
int canDoToMenu[] = {FALSE, TRUE, TRUE, FALSE,
	TRUE, FALSE, TRUE, TRUE};
/* "item" needs an extra entry at the end */
Window item[] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
int buttonFunc[3] = {default_left, default_middle, default_right};
int itemcount, itemWidth, itemHeight;
int menuWidth, menuHeight, menuX, menuY;
char code[] = "srmilzc";	/* button assignment codes for command line */
int skinny = FALSE, twoRows = FALSE, vertical = FALSE;
int lastMenuOp = -1;
int doingOp = FALSE;

int savex, savey;		/* Where and what the popup menu obscures */
Pixmap saveScreen;
Pixmap menuImage = 0;		/* What the popup menu looks like */
int popupSaved = FALSE;		/* True if a popup image is saved */

int reverse;			/* whether to reverse the normal colors */
int buttonGXfunc;		/* function to put up the button picture */

extern XContext assoc_context;
XWindowAttributes root_info;

char *index();

main(argc, argv)
	int argc;
	char **argv;
{
	Window w;
	BEvent button;
	int raisedMenu = FALSE;

	SetUpEverything(argc, argv);

	while (TRUE) {
	    GetButton(&button);

	    /* If it's a ButtonRelease ignore; it's just left
	       over from some old click */

	    if (button.type == ButtonRelease)
	    {
		if (popup) PopupRelease(button.xbutton.button);
		continue;
	    }
	    Window w = (button.xbutton.subwindow != None) ? button.xbutton.subwindow : button.xbutton.window;

	    /* If in background, raise menu or move back if just raised.
	       If using popup windows, map the popup window.  Only do this
	       as long as the button is not bound to Select */

	    if (w == root && NonSelect(&button)) {
		if (popup) MapPopup(button.xbutton.x, button.xbutton.y);
		else {
		    if (raisedMenu) XMoveWindow(dpy, menu, menuX, menuY);
		    else XRaiseWindow(dpy, menu);
		    raisedMenu = TRUE;
		}
		continue;
	    } else raisedMenu = FALSE;

	    /* If in menu, do appropriate function */

	    if (w == menu || IsMenuItem(w)) {
		ProcessMenuFunction(&button);
		if (popup) UnmapPopup();
		continue;
	    }

	    /* Otherwise do preassigned button function */

	    if (button.xbutton.button == Button1 ||
		button.xbutton.button == Button2 ||
		button.xbutton.button == Button3)
	    	DoButtonFunc(&button, w);
	}
}

PopupRelease(which)
    int which;
{
    XWindowAttributes a;
    Window child;
    int i, x, y;

    XGetWindowAttributes(dpy, menu, &a);
    if (a.map_state != IsViewable) return;
    QueryMouse(menu, &x, &y, &child);
    UnmapPopup();
    for (i = 0; i < itemcount; i++)
        if (item[i] == child) {
            lastMenuOp = i;
            RunOperation(i, which);
            break;
        }
}

IsMenuItem(w)
	Window w;
{
	int i = 0;
	for (; i < itemcount; i++)
		if (item[i] == w) return TRUE;
	return FALSE;
}

SetUpEverything(argc, argv)
	int argc;
	char **argv;
{
	char *mfname = default_menu_font;	/* font to use */
	char *sfname = default_size_font;	/* font to use */
	char *ifname = default_icon_font;	/* font to use */
	char *location = "";
	char display[256];		/* display to use */

	frameWidth = default_frame_width;
	mask = default_mask;
	iconifyDelta = default_iconify_delta;
	menuX = menuY = 0;
	freeze = TRUE;
	popup = FALSE;
	reverse = FALSE;

	ProcessArgs(argc, argv, display, &mfname, &sfname, &ifname, &location);
	OpenDisplay (display);
	GetDefaults(argv[0], &mfname, &sfname, &ifname, &location);
	ProcessArgs(argc, argv, display, &mfname, &sfname, &ifname, &location);
	StoreCursors();
	StorePixmaps();
	SetUpFonts(mfname, sfname, ifname);
	SetUpMenu(location);
	GrabButtons();
	InitializeWm();
}

GetDefaults(progname, mfname, sfname, ifname, location)
	char *progname;
	char **mfname, **sfname, **ifname, **location;
{
	register char *option;
	int newmask = 0;

	if ((option = XGetDefault(dpy, progname,"MenuFont")) != NULL) {
	    *mfname = option;
	}
	if ((option = XGetDefault(dpy, progname,"SizeFont")) != NULL) {
	    *sfname = option;
	}
	if ((option = XGetDefault(dpy, progname,"IconFont")) != NULL) {
	    *ifname = option;
	}	
	if ((option = XGetDefault(dpy, progname,"ReverseVideo")) != NULL) {
	    if (strcmp(option, "on") == 0) reverse = TRUE;
	}
	if ((option = XGetDefault(dpy, progname,"FrameWidth")) != NULL) {
	    frameWidth = atoi(option);
	}
	if ((option = XGetDefault(dpy, progname,"IconifyDelta")) != NULL) {
	    iconifyDelta = atoi(option);
	}
	if ((option = XGetDefault(dpy, progname,"MenuFormat")) != NULL) {
	    if (index(option, 't') != NULL) skinny = TRUE;
	    if (index(option, '2') != NULL) twoRows = skinny = TRUE;
	    if (index(option, 'v') != NULL) vertical = skinny = TRUE;
	}
	if ((option = XGetDefault(dpy, progname,"Freeze")) != NULL) {
	    if (strcmp(option, "off") == 0) freeze = FALSE;
	}
	if ((option = XGetDefault(dpy, progname,"KeyCombination")) != NULL) {
	    if (index(option, 'c') != NULL) newmask |= ControlMask;
	    if (index(option, 's') != NULL) newmask |= ShiftMask;
	    if (index(option, 'm') != NULL) newmask |= Mod1Mask;
	    if (index(option, 'l') != NULL) newmask |= LockMask;
	    if (index(option, 'n') != NULL) mask = 0;
	    else if (newmask) mask = newmask;
	}
	if ((option = XGetDefault(dpy, progname,"LeftButton")) != NULL) {
	    AssignButton(Button1, option[0]);
	}
	if ((option = XGetDefault(dpy, progname,"MiddleButton")) != NULL) {
	    AssignButton(Button2, option[0]);
	}
	if ((option = XGetDefault(dpy, progname,"RightButton")) != NULL) {
	    AssignButton(Button3, option[0]);
	}
	if ((option = XGetDefault(dpy, progname,"Geometry")) != NULL) {
	    *location = option;
	}

}

ProcessArgs(argc, argv, display, mfname, sfname, ifname, location)
	int argc;
	char **argv;
	char *display;
	char **mfname, **sfname, **ifname, **location;
{
	int i, newmask = 0, none = FALSE;
	register char *arg;

	for (i = 1; i < argc; i++) {
	    arg = argv[i];
	    switch (*arg) {
		case '\0':
		    continue;

		case '-':
		    arg++;
		    if (*arg == '\0') mask = 0;
		    else {
			newmask = 0;
			for (; *arg; arg++) {
			    switch (*arg) {
				case 'h':
				    Syntax();
				    break;

				case 'c':
				    newmask |= ControlMask;
				    break;

				case 's':
				    newmask |= ShiftMask;
				    break;

				case 'm':
				    newmask |= Mod1Mask;
				    break;

				case 'l':
				    newmask |= LockMask;
				    break;

				case 'n':
				    none = TRUE;
				    break;

				case 'f':
				    freeze = FALSE;
				    break;				

				case 'r':
				    reverse = TRUE;
				    break;

				case '2':
				    twoRows = skinny = TRUE;
				    vertical = FALSE;
				    break;

				case 'v':
				    vertical = skinny = TRUE;
				    twoRows = FALSE;
				    break;

				case 't':
				    skinny = TRUE;
				    vertical = twoRows = FALSE;
				    break;

				default:
				    Syntax();
				    break;
			    }
			}
			if (newmask) mask = newmask;
			if (none) mask = 0;
		    }
		    break;

		case '@':
		    frameWidth = atoi(arg+1);
		    if (frameWidth < 0 || frameWidth > 100) {
			errno = EDOM;
			perror("xnwm:");
		    }
		    break;

		case '%':
		    iconifyDelta = atoi(arg+1);
		    break;

		case '=':
		    *location = arg+1;
		    break;

		default:
		    if (arg[1] == '=') {
			switch (*arg) {
			    case 'l':
			        AssignButton(Button1, arg[2]);
				break;

			    case 'm':
			        AssignButton(Button2, arg[2]);
				break;

			    case 'r':
			        AssignButton(Button3, arg[2]);
				break;

			    default:
				Syntax();
				break;				
			}
		    } else if (arg[0] == 'f' && arg[2] == '=') {
			switch (arg[1]) {
			    case 'm':
				*mfname = arg+3;
				break;

			    case 's':
				*sfname = arg+3;
				break;

			    case 'i':
				*ifname = arg+3;
				break;

			    default:
				Syntax();
				break;
			}
		    } else strcpy(display, arg);
	    }
	}

	if (buttonFunc[Button3 - 1] == popup_button ||
		buttonFunc[Button2 - 1] == popup_button ||
		buttonFunc[Button1 - 1] == popup_button) {
    	    popup = vertical = skinny = TRUE;
	}
}

AssignButton(which, arg)
	int which;
	char arg;
{
	char *ch;

	if (arg == '\0') {
	    buttonFunc[which - 1] = unassigned_button;
	    return;
	} else if (arg == 'p') {
	    buttonFunc[which - 1] = popup_button;
	    return;
	}
	ch = index(code, arg);
	if (ch == NULL) {
	    errno = EDOM;
	    perror ("xnwm:");
	} else buttonFunc[which - 1] = ch - code;
}

Syntax()
{
	puts("Usage: xnwm {-csmln} {-f} {-r} {-2vt} {@[framewidth]}");
	puts("       {%[iconifyDelta]} {=[{+-}xoff[{+-}yoff]]}");
	puts("       {l={srmilzcp}} {m={srmilzcp}} {r={srmilzcp}}");
	puts("       {fm=menu_font} {fs=size_font} {fi=icon_font}");
	puts("       {[host]:vs}");	/* whew */

	exit(0);
}

OpenDisplay(display)
	char *display;
{
	dpy = XOpenDisplay(display);
	if (dpy == NULL) {
	    fprintf(stderr, "%s: Can't open display '%s'\n",
		    "xnwm" , XDisplayName(display));
	    exit(1);
	}

	screen = DefaultScreen(dpy);
	root = RootWindow(dpy, screen);
	status = XGetWindowAttributes(dpy, root, &root_info);
        if (status == None) {
	    Error("Can't acquire root window information from X server.");
        }
	
	screen_height = root_info.height;
	screen_width = root_info.width;

	XSelectInput(dpy, root,
		ButtonPressMask | ButtonReleaseMask | StructureNotifyMask | FocusChangeMask);

	unsigned long bp = BlackPixel(dpy, screen);
	unsigned long wp = WhitePixel(dpy, screen);
	static char solid_bits[] = { 0x01 };

	Pixmap black_pixmap = XCreatePixmapFromBitmapData(
	    dpy, root, solid_bits, 1, 1,
	    bp, bp, DefaultDepth(dpy, screen)
	);

	Pixmap white_pixmap = XCreatePixmapFromBitmapData(
	    dpy, root, solid_bits, 1, 1,
	    wp, wp, DefaultDepth(dpy, screen)
	);

	if (reverse) {
	    bgColor = bp;
	    bgPixmap = black_pixmap;
	    fgColor = wp;
	    fgPixmap = white_pixmap;
	    buttonGXfunc = GXor;
	} else {
	    bgColor = wp;
	    bgPixmap = white_pixmap;
	    fgColor = bp;
	    fgPixmap = black_pixmap;
	    buttonGXfunc = GXand;
	}
}

StoreCursors()
{
	Pixmap source, mask;
    	XColor fg_xcolor, bg_xcolor;

    	source = XCreateBitmapFromData(dpy, root, (char *)nwm_bits, nwm_width, nwm_height);
    	if (source == None) {
    	    Error("Couldn't create source bitmap in StoreCursors");
    	}

    	mask = None; 

    	fg_xcolor.pixel = fgColor;
    	bg_xcolor.pixel = bgColor;
    	XQueryColor(dpy, DefaultColormap(dpy, DefaultScreen(dpy)), &fg_xcolor);
    	XQueryColor(dpy, DefaultColormap(dpy, DefaultScreen(dpy)), &bg_xcolor);

    	wmCursor = XCreatePixmapCursor(dpy, source, mask, 
    	                               &fg_xcolor, &bg_xcolor, 
    	                               1, 1);

    	XFreePixmap(dpy, source);

    	if (wmCursor == None) {
            Error("Couldn't store wmCursor in StoreCursors");
    	}
}

StorePixmaps()
{
	static unsigned char gray_bits[32] = {
            0xaa, 0xaa, 0x55, 0x55,
    	    0xaa, 0xaa, 0x55, 0x55,
    	    0xaa, 0xaa, 0x55, 0x55,
    	    0xaa, 0xaa, 0x55, 0x55,
    	    0xaa, 0xaa, 0x55, 0x55,
    	    0xaa, 0xaa, 0x55, 0x55,
    	    0xaa, 0xaa, 0x55, 0x55,
    	    0xaa, 0xaa, 0x55, 0x55
	};
	int depth = DefaultDepth(dpy, screen);

	buttonPixmap[Button3 - 1] =
		XCreatePixmapFromBitmapData(dpy, root,
		(caddr_t) rbutton_bits, button_width, button_height, bgColor, fgColor, depth);

	buttonPixmap[Button2 - 1] =
		XCreatePixmapFromBitmapData(dpy, root,
		(caddr_t) mbutton_bits, button_width, button_height, bgColor, fgColor, depth);

	buttonPixmap[Button1 - 1] =
		XCreatePixmapFromBitmapData(dpy, root,
		(caddr_t) lbutton_bits, button_width, button_height, bgColor, fgColor, depth);

	gray = XCreatePixmapFromBitmapData(dpy, root,
		(caddr_t) gray_bits, 16, 16, bgColor, fgColor, depth);
}

Pixmap MakePixmap(width, height, bits, fg, bg)
	int width, height;
	caddr_t bits;
	int fg, bg;
{
	Pixmap p;

	int depth = DefaultDepth(dpy, screen);
	p = XCreatePixmapFromBitmapData(dpy, root, bits, width, height, fg, bg, depth);
	if (p == None) Error("Couldn't make pixmap in MakePixmap");
	return p;
}

SetUpFonts(mfname, sfname, ifname)
	char *mfname, *sfname, *ifname;
{
	menufont = XLoadQueryFont(dpy, mfname);
	if (menufont == None) Error("Couldn't store menu font in SetUpFont");
	sizefont = XLoadQueryFont(dpy, sfname);
	if (sizefont == None) Error("Couldn't store size font in SetUpFont");
	iconfont = XLoadQueryFont(dpy, ifname);
	if (iconfont == None) Error("Couldn't store icon font in SetUpFont");
}

SetUpMenu(location)
	char *location;
{
	register int i = 0;
	int width = 0, textwidth;
	int x, y;
	char xSign, ySign;

	while (label[i][0] != '\0') {
	    textwidth = XTextWidth(menufont, label[i], strlen(label[i]));
	    if (textwidth == 0) {
		Error("Couldn't query string width in SetUpMenu");
	    }
	    if (textwidth > width) width = textwidth;
	    i++;
	}

	itemcount = i;
	if (skinny) {
	    itemWidth = 1 + 3 + width + 3 + button_width + 3 + 1;
	} else itemWidth = screen_width / itemcount;
	itemHeight = 20;

	if (vertical) {
	    menuWidth = itemWidth;
	    menuHeight = itemcount * itemHeight;
	} else if (twoRows) {
	    menuWidth = itemWidth * ((itemcount+1) >> 1);
	    menuHeight =  itemHeight * 2;
	} else {
	    menuWidth = itemWidth * itemcount;
	    menuHeight = itemHeight;
	}
	if (!popup && *location != '\0') {
	    /* Interpret the location string */

	    InterpLocation(location, &x, &y, &xSign, &ySign);

	    if (xSign == '+') menuX = x;
	    else menuX = screen_width - x - menuWidth;

	    if (ySign == '+') menuY = y;
	    else menuY = screen_height - y - menuHeight;
	}

	menu = XCreateSimpleWindow(dpy, root, menuX, menuY, menuWidth, menuHeight,
		1, fgPixmap, bgPixmap);
	if (menu == None) Error ("Couldn't open menu in SetUpMenu");
	XStoreName(dpy, menu, "xnwm menu");
	XDefineCursor(dpy, menu, wmCursor);

	if (popup) XSelectInput(dpy, menu, LeaveWindowMask);
	else XSelectInput(dpy, menu, ExposureMask);

	if (!popup) {
	    x = y = -1;

	    for (i = 0; i < itemcount; i++) {
		if (twoRows && i == (itemcount+1) >> 1) {
		    y = itemHeight;
		    x = -1;
		}
		item[i] = XCreateSimpleWindow (dpy, menu, x, y, itemWidth, itemHeight, 1,
			fgPixmap, bgPixmap);
		if (item[i] == None) Error ("Couldn't open item in SetUpMenu");
		if (vertical) y += itemHeight;
		else x += itemWidth;
		XSelectInput(dpy, item[i], ExposureMask | ButtonPressMask | ButtonReleaseMask);
	    }
	    XMapSubwindows(dpy, menu);
	    XMapWindow(dpy, menu);
	}

	menuWidth += 2;		/* Consider the border in from now on */
	menuHeight += 2;

	/* Don't draw anything; the expose event will cause that */
}

InterpLocation(location, x, y, xSign, ySign)
	register char *location;
	register int *x, *y;
	char *xSign, *ySign;
{
	*xSign = *location;

	switch (*location) {
	    case '+':
	    case '-':
		location++;
		*x = 0;
		while(*location >= '0' && *location <= '9') {
		    *x = 10 * *x + (*location++ - '0');
		}
		break;

	    default:
		Syntax();
		break;
	}

	*ySign = *location;

	switch (*location) {
	    case '+':
	    case '-':
		location++;
		*y = 0;
		while(*location >= '0' && *location <= '9') {
		    *y = 10 * *y + (*location++ - '0');
		}
		break;

	    default:
		Syntax();
		break;
	}

	if (*location != '\0') Syntax();
}

GrabButtons()
{
	register int i;

	for (i = 0; i < 3; i++) {
	    if (buttonFunc[i] != unassigned_button) {
		status = XGrabButton(dpy, i + 1, mask, root,
			False, ButtonPressMask|ButtonReleaseMask,
			GrabModeAsync, GrabModeAsync, None,
			wmCursor);
		if (status == None) {
		    Error("Couldn't grab button in GrabButtons");
		}
	    }
	}
}

ProcessMenuFunction(button)
	BEvent *button;
{
	register int i = 0;

	Window w = (button->xbutton.subwindow != None) ? button->xbutton.subwindow : button->xbutton.window;
	while (item[i] != None && item[i] != w) i++;

	if (item[i]) {
	    InvertButton(i);
	    DoOperation(i, button->xbutton.button);
	    DisplayButton(i);
	    lastMenuOp = i;
	}
}

DoOperation(i, which)
	int i, which;
{
	BEvent newbutton;
	XWindowAttributes winfo;

	/* First wait for the upbutton; if it doesn't occur or
	   occurs in a different window abort */

	GetButton(&newbutton);
	Window w = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;
	if (!MatchUp(newbutton, which) || w != item[i]) return;

	doingOp = TRUE;
	RunOperation(i, which);
}

RunOperation(i, which)
	int i, which;
{
	BEvent newbutton;
	XWindowAttributes winfo;
	Window w = root;

	/* If the function needs a window, get one */

	if (needsWindow[i]) {
	    status = XGrabPointer(
	        dpy,                                /* Display* connection */
	        root,                               /* Window to grab */
	        False,                              /* owner_events: False routes all events to grab_window */
	        ButtonPressMask | ButtonReleaseMask,/* Event mask (X10 used ButtonPress | ButtonRelease) */
	        GrabModeAsync,                      /* pointer_mode */
	        GrabModeAsync,                      /* keyboard_mode */
	        None,                               /* confine_to window (None = unconfined) */
	        wmCursor,                           /* Cursor to display */
	        CurrentTime                         /* Timestamp */
	    );
	    if (status != GrabSuccess) Error ("Couldn't grab mouse in DoOperation");
	    GetButton(&newbutton);

	    /* This should be the same button as was pushed to select
	       the function */

	    if (!MatchDown(newbutton, which)) {
		XUngrabPointer(dpy, CurrentTime);
		doingOp = FALSE;
		return;
	    }

	    w = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;
	    if (w == 0) w = root;
	    QueryWindow(w, &winfo);
	}

	/* Now call the appropriate function */

	if (canDoToMenu[i] || w != menu) {
	    (*menuOp[i])(which, w, &winfo);
	}
	doingOp = FALSE;

	if (needsWindow[i]) XUngrabPointer(dpy, CurrentTime);
}

/* Returns whether or not the button is bound to Select */

int NonSelect(button)
	BEvent *button;
{
	int which = button->xbutton.button;	/* 1, 2, or 3 */
	int func = buttonFunc[which - 1];

	return (func < 0 || menuOp[func] != Select);
}

DoButtonFunc(button, w)
	BEvent *button;
	Window w;
{
	int which = button->xbutton.button;	/* 1, 2, or 3 */
	register int func = buttonFunc[which - 1];
	XWindowAttributes winfo;

	if (func == unassigned_button) {
	    Unassigned();
	    return;
	}

	/* popup_button signifies the button to map the popup window */

	if (func == popup_button) {
	    MapPopup(button->xbutton.x, button->xbutton.y);
	    return;
	}

	if (w == 0) w = root;

	if (needsWindow[func]) {
	    status = XGrabPointer(
                dpy,                                /* Display *display */
                root,                               /* Window grab_window */
                False,                              /* Bool owner_events */
                ButtonPressMask | ButtonReleaseMask,/* unsigned int event_mask */
                GrabModeAsync,                      /* int pointer_mode */
                GrabModeAsync,                      /* int keyboard_mode */
                None,                               /* Window confine_to */
                wmCursor,                           /* Cursor cursor */
                CurrentTime                         /* Time time */
            );
            if (status != GrabSuccess) Error ("Couldn't grab mouse in DoButtonFunc");
	    QueryWindow(w, &winfo);
	}

	InvertButton(func);
	(*menuOp[func])(which, w, &winfo);
	DisplayButton(func);

	if (needsWindow[func]) XUngrabPointer(dpy, CurrentTime);
}

Unassigned()
{
	XBell (dpy, 3);
}

MapPopup(int x, int y)
{
	Window w;
	register int i;

	/* If there's not a saved popup image, create the buttons */

	if (!popupSaved) {	/* Create the items */
	    XDestroySubwindows(dpy, menu);	/* Get rid of old items */
	    int iy = -1;
	    for (i = 0; i < itemcount; i++) {
		item[i] = XCreateSimpleWindow (dpy, menu, -1, iy, itemWidth, itemHeight, 1,
			fgPixmap, bgPixmap);
		if (item[i] == None) Error ("Couldn't open item in MapPopup");
		XSelectInput(dpy, item[i], ExposureMask | ButtonPressMask | ButtonReleaseMask);
		iy += itemHeight;
	    }
	    XMapSubwindows(dpy, menu);
	}

	x -= menuWidth >> 1;
	if (lastMenuOp == -1) y -= menuHeight >> 1;
	else y -= lastMenuOp * (itemHeight+1) + (itemHeight >> 1);

	if (x < 0) x = 0;
	else if (x + menuWidth > screen_width) {
	    x = screen_width - menuWidth;
	}

	if (y < 0) y = 0;
	else if (y + menuHeight > screen_height) {
	    y = screen_height - menuHeight;
	}

	if (freeze) {
	    savex = x;
	    savey = y;
	    XGrabServer(dpy);
	    
	    XGCValues gcv;
	    gcv.subwindow_mode = IncludeInferiors;
	    GC rootGC = XCreateGC(dpy, root, GCSubwindowMode, &gcv);

	    saveScreen = XCreatePixmap(dpy, root, menuWidth, menuHeight, DefaultDepth(dpy, DefaultScreen(dpy)));
	    if (saveScreen == None) Error("Couldn't save screen in MapPopup");

	    XCopyArea(dpy, root, saveScreen, rootGC, x, y, menuWidth, menuHeight, 0, 0);
	    XFreeGC(dpy, rootGC);
	}

	XMoveWindow(dpy, menu, x, y);
	XMapWindow(dpy, menu);

	for (i = 0; i < itemcount; i++) DisplayButton(i);
	QueryMouse(root, &x, &y, &w);
	if (w != menu) UnmapPopup();
}

UnmapPopup()
{
	register int x, y, i;

	GC copy_gc;
	XGCValues gcv;

	gcv.function = GXcopy;
	gcv.plane_mask = AllPlanes;
	gcv.graphics_exposures = False; 

	copy_gc = XCreateGC(dpy, root, GCFunction | GCPlaneMask | GCGraphicsExposures, &gcv);

	if (freeze && saveScreen != 0) {
	    XUnmapWindow(dpy, menu);
	    XCopyArea(dpy, saveScreen, root, copy_gc, 0, 0, menuWidth, menuHeight, savex, savey);
	    XFreePixmap(dpy, saveScreen);
	    XUngrabServer(dpy);
	    saveScreen = 0;
	} else XUnmapWindow(dpy, menu);

	/* Now set things up so we don't have to map everything next time */
	XFreeGC(dpy, copy_gc);
}

/* Undo the popup menu caching.  We can't just test popupSaved, since
   it gets set in UnmapPopup and we might be called in between */

UnsavePopup()
{
	if (menuImage != 0) {
	    XFreePixmap(dpy, menuImage);
	    menuImage = 0;
	}

	if (popupSaved) popupSaved = FALSE;
}

InvertButton(i)
	int i;
{
	if (item[i] == 0) return;

	GC invert_gc;
	XGCValues gcv;

	gcv.function = GXinvert;
	gcv.plane_mask = 1;

	invert_gc = XCreateGC(dpy, root, GCFunction | GCPlaneMask, &gcv);
	XFillRectangle(dpy, item[i], invert_gc, 0, 0, 200, 200);
	XFreeGC(dpy, invert_gc);
}

DisplayButton(i)
	int i;
{
	register int j;

	if (item[i] == 0) return;

	GC menuGC;
	XGCValues gcv;
	unsigned long mask = GCForeground | GCBackground | GCFont | GCGraphicsExposures;

	gcv.foreground = fgColor;
	gcv.background = bgColor;
	gcv.font = menufont->fid;
	gcv.graphics_exposures = False;

	menuGC = XCreateGC(dpy, RootWindow(dpy, DefaultScreen(dpy)), mask, &gcv);

	XSetForeground(dpy, menuGC, bgColor);
        XFillRectangle(dpy, item[i], menuGC, 0, 0, 200, 200);

        XSetForeground(dpy, menuGC, fgColor);
        XSetBackground(dpy, menuGC, bgColor);
        XDrawImageString(dpy, item[i], menuGC, 3, 3 + menufont->ascent,
                         label[i], strlen(label[i]));

        for (j = 0; j < 3; j++) {
            if (buttonFunc[j] == i) {
                XSetFunction(dpy, menuGC, buttonGXfunc);
                XSetPlaneMask(dpy, menuGC, AllPlanes);

                XCopyArea(dpy, buttonPixmap[j], item[buttonFunc[j]], menuGC,
                          0, 0, button_width, button_height,
                          itemWidth - button_width - 3, 4);

                XSetFunction(dpy, menuGC, GXcopy);
            }
        }
	XFreeGC(dpy, menuGC);
}

IconifyOrDeIconify(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	if (w == root) return;

	/* If we're trying to iconify an icon deiconify instead */
	XPointer data;
	if (XFindContext(dpy, w, assoc_context, &data) == 0) Deiconify(which, w, winfo);
	else Iconify(which, w, winfo);
}

/* ARGSUSED */

Assign(which, w, winfo)
	int which;
	Window w;
	XWindowAttributes *winfo;
{
	register int i;
	int choice, cleared = FALSE;
	BEvent newbutton;
	Window neww;

	/* First make sure the new click was in the menu; if not
	   clear that button */

	if (w != menu) return;

	/* Now get rid of the old function assigned this button. But, don't
	   deassign the popup window button! */

	choice = buttonFunc[which - 1];
	if (choice == popup_button) return;

	if (popup) UnsavePopup();	/* The saved popup menu is invalid */

	if (choice >= 0) {
	    XClearWindow(dpy, item[choice]);
	    buttonFunc[which - 1] = unassigned_button;
	    DisplayButton(choice);
	    cleared = TRUE;
	}

	/* Now find out which subwindow we were in */

	w = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;
	for (i = 0; item[i] != None && item[i] != w; i++) {}

	/* Can't assign Assign */

	if (menuOp[i] == NULL || menuOp[i] == Assign) {
	    if (cleared) XUngrabButton(dpy, which, mask, w);
	    return;
	}

	/* Now wait for the release; if it doesn't occur abort */

	GetButton(&newbutton);
	if (!MatchUp(newbutton, which)) {
	    if (cleared) XUngrabButton(dpy, which, mask, w);
	    return;
	}

	neww = (newbutton.xbutton.subwindow != None) ? newbutton.xbutton.subwindow : newbutton.xbutton.window;

	if (neww != w) {
	    if (cleared) XUngrabButton(dpy, which, mask, w);
	    return;
	}

	/* Now assign that function to the button */

	buttonFunc[which - 1] = i;

	GC copy_gc;
	XGCValues gcv;

	gcv.function = buttonGXfunc;
	gcv.plane_mask = AllPlanes;
	gcv.graphics_exposures = False; 

	copy_gc = XCreateGC(dpy, root, GCFunction | GCPlaneMask | GCGraphicsExposures, &gcv);

	XCopyArea(dpy, buttonPixmap[which - 1], item[i], copy_gc,
          	0, 0,                         /* src_x, src_y */
          	button_width, button_height,  /* width, height */
          	itemWidth - button_width - 3, 4);

	if (!cleared) {			/* New assignment */
		status = XGrabButton(dpy, which, mask, root,
			False, ButtonPressMask|ButtonReleaseMask,
			GrabModeAsync, GrabModeAsync, None,
			wmCursor);
		if (status != GrabSuccess) Error ("Couldn't grab button in Assign");
	}
	XFreeGC(dpy, copy_gc);
}

/* Returns whether or not this is a real event */

int GetEvent(event)
	XEvent *event;
{
	XButtonEvent *be = (XButtonEvent *) event;
	XLeaveWindowEvent *lwe = (XLeaveWindowEvent *) event;
	XExposeEvent *ee = (XExposeEvent *) event;
	XUnmapEvent *ue = (XUnmapEvent *) event;
	XFocusChangeEvent *fce = (XFocusChangeEvent *) event;
	XWindowAttributes winfo;
	char *iconName;

	XNextEvent(dpy, event);

	/* If it's in the base window, no trouble */

	if (event->type == Expose && IsMenuItem(ee->window)) {
	    RefreshMenu(ee->window);
	    return FALSE;
	}
	if (event->type == ButtonPress || event->type == ButtonRelease) {
	    be->state &= 0xff;
	    return TRUE;
	}
	if (event->xany.window == root) {
	    if (event->type == ConfigureNotify) FrameFocus();
	    return FALSE;
	}
	if (event->xany.window == menu) {
	    if (event->type == LeaveNotify && lwe->detail != NotifyInferior && !doingOp) UnmapPopup();
	    return FALSE;
	}
	if (event->type == NoExpose || event->type == GraphicsExpose || event->type == MappingNotify)
	    return FALSE;

	/* Let's see if it's in an icon */

	XPointer data;
	if (XFindContext(dpy, event->xany.window, assoc_context, &data) != 0)
	return FALSE;
	if (event->type != Expose && event->type != KeyPress)
	return FALSE;
	
	iconName = NULL;
	if (!XGetIconName(dpy, (Window)data, &iconName) || !iconName)
	XFetchName(dpy, (Window)data, &iconName);
	char *name = strdup(iconName ? iconName : "");
	if (iconName) XFree(iconName);
	
	if (event->type == KeyPress) {
	EditIconName((XKeyPressedEvent *)be, name);  /* takes ownership */
	return FALSE;
	}
	XClearWindow(dpy, ee->window);
	GC gc = XCreateGC(dpy, ee->window, 0, NULL);
	XSetFont(dpy, gc, iconfont->fid);
	XSetForeground(dpy, gc, fgColor);
	XSetBackground(dpy, gc, bgColor);
	XDrawImageString(dpy, ee->window, gc, 4, 4 + iconfont->ascent,
			name, strlen(name));
	XFreeGC(dpy, gc);
	free(name);
	return FALSE;
}

GetButton(event)
	BEvent *event;
{
	while (!GetEvent(event)) ;
}

RefreshMenu(w)
	Window w;
{
	register int i;
	
	for (i = 0; i < itemcount && item[i] != w; i++) {}
	if (i >= itemcount) return;
	DisplayButton(i);
}

Error(string)
	char *string;
{
	fprintf(stderr, "\nxmwm: %s", string);
	fprintf(stderr, "\n\n");

	if (errno != 0) {
		perror("xwm");
		fprintf(stderr, "\n");
	}

	exit(1);
}

Flush()
{
	XFlush(dpy);
}

Sync()
{
	XSync(dpy, FALSE);
}
