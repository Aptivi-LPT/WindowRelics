

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	StoreCursors - This subroutine stores all the cursors used
 *	by the X Window System window manager (xwm).
 *
 *	File:		StoreCursors.c
 */

#include "xwm.h"
#include <X11/Xlib.h>

#ifndef lint
static char *rcsid_StoreCursors_c = "$Header: StoreCursors.c,v 10.3 86/02/01 16:10:10 tony Rel $";
#endif

/*
 * Include the cursor definition files.
 */
#include "cursors/arrow_cross.cursor"
#include "cursors/arrow_cross_mask.cursor"
#include "cursors/ll_angle.cursor"
#include "cursors/ll_angle_mask.cursor"
#include "cursors/ul_angle.cursor"
#include "cursors/ul_angle_mask.cursor"
#include "cursors/lr_angle.cursor"
#include "cursors/lr_angle_mask.cursor"
#include "cursors/ur_angle.cursor"
#include "cursors/ur_angle_mask.cursor"
#include "cursors/top_tee.cursor"
#include "cursors/top_tee_mask.cursor"
#include "cursors/left_tee.cursor"
#include "cursors/left_tee_mask.cursor"
#include "cursors/bottom_tee.cursor"
#include "cursors/bottom_tee_mask.cursor"
#include "cursors/right_tee.cursor"
#include "cursors/right_tee_mask.cursor"
#include "cursors/dot.cursor"
#include "cursors/dot_mask.cursor"
#include "cursors/circle.cursor"
#include "cursors/circle_mask.cursor"
#include "cursors/xterm.cursor"
#include "cursors/xterm_mask.cursor"
#include "cursors/icon.cursor"
#include "cursors/icon_mask.cursor"

/*
 * Store all the cursors into global variables.
 */
StoreCursors()
{
    unsigned int bp = BlackPixel(dpy, screen);
    unsigned int wp = WhitePixel(dpy, screen);
    XColor fg, bg;

    fg.pixel = wp;
    bg.pixel = bp;
    XQueryColor(dpy, DefaultColormap(dpy, DefaultScreen(dpy)), &fg);
    XQueryColor(dpy, DefaultColormap(dpy, DefaultScreen(dpy)), &bg);

    /*
     * Main xwm cursor and movement cursor.
     */
    Pixmap source1 = XCreateBitmapFromData(dpy, root, (char *)arrow_cross_bits, arrow_cross_width, arrow_cross_height);
    Pixmap mask1 = XCreateBitmapFromData(dpy, root, (char *)arrow_cross_mask_bits, arrow_cross_width, arrow_cross_height);
    ArrowCrossCursor = XCreatePixmapCursor(
    	dpy,
	source1, mask1,
    	&fg, &bg,
	8, 8
    );
    if (ArrowCrossCursor == FAILURE) {
	Error("StoreCursors -> Unable to store ArrowCrossCursor.");
    }

    /*
     * Upper left angle cursor used to resize windows.
     */
    Pixmap source2 = XCreateBitmapFromData(dpy, root, (char *)ul_angle_bits, ul_angle_width, ul_angle_height);
    Pixmap mask2 = XCreateBitmapFromData(dpy, root, (char *)ul_angle_mask_bits, ul_angle_width, ul_angle_height);
    ULAngleCursor = XCreatePixmapCursor(
    	dpy,
	source2, mask2,
    	&fg, &bg,
	2, 2
    );
    if (ULAngleCursor == FAILURE) {
	Error("StoreCursors -> Unable to store ULAngleCursor.");
    }

    /*
     * Lower left angle cursor used to resize windows.
     */
    Pixmap source3 = XCreateBitmapFromData(dpy, root, (char *)ll_angle_bits, ll_angle_width, ll_angle_height);
    Pixmap mask3 = XCreateBitmapFromData(dpy, root, (char *)ll_angle_mask_bits, ll_angle_width, ll_angle_height);
    LLAngleCursor = XCreatePixmapCursor(
    	dpy,
	source3, mask3,
    	&fg, &bg,
	2, 15
    );
    if (LLAngleCursor == FAILURE) {
	Error("StoreCursors -> Unable to store LLAngleCursor.");
    }

    /*
     * Lower right angle cursor used to resize windows.
     */
    Pixmap source4 = XCreateBitmapFromData(dpy, root, (char *)lr_angle_bits, lr_angle_width, lr_angle_height);
    Pixmap mask4 = XCreateBitmapFromData(dpy, root, (char *)lr_angle_mask_bits, lr_angle_width, lr_angle_height);
    LRAngleCursor = XCreatePixmapCursor(
    	dpy,
	source4, mask4,
    	&fg, &bg,
	15, 15
    );	
    if (LRAngleCursor == FAILURE) {
	Error("StoreCursors -> Unable to store LRAngleCursor.");
    }

    /*
     * Upper right angle cursor used to resize windows.
     */
    Pixmap source5 = XCreateBitmapFromData(dpy, root, (char *)ur_angle_bits, ur_angle_width, ur_angle_height);
    Pixmap mask5 = XCreateBitmapFromData(dpy, root, (char *)ur_angle_mask_bits, ur_angle_width, ur_angle_height);
    URAngleCursor = XCreatePixmapCursor(
    	dpy,
	source5, mask5,
    	&fg, &bg,
	15, 2
    );	
    if (URAngleCursor == FAILURE) {
	Error("StoreCursors -> Unable to store URAngleCursor.");
    }

    /*
     * Top tee cursor used to resize windows.
     */
    Pixmap source6 = XCreateBitmapFromData(dpy, root, (char *)top_tee_bits, top_tee_width, top_tee_height);
    Pixmap mask6 = XCreateBitmapFromData(dpy, root, (char *)top_tee_mask_bits, top_tee_width, top_tee_height);
    TopTeeCursor = XCreatePixmapCursor(
    	dpy,
	source6, mask6,
    	&fg, &bg,
	8, 2
    );	
    if (TopTeeCursor == FAILURE) {
	Error("StoreCursors -> Unable to store TopTeeCursor.");
    }

    /*
     * Left tee cursor used to resize windows.
     */
    Pixmap source7 = XCreateBitmapFromData(dpy, root, (char *)left_tee_bits, left_tee_width, left_tee_height);
    Pixmap mask7 = XCreateBitmapFromData(dpy, root, (char *)left_tee_mask_bits, left_tee_width, left_tee_height);
    LeftTeeCursor = XCreatePixmapCursor(
    	dpy,
	source7, mask7,
    	&fg, &bg,
	2, 8
    );	
    if (LeftTeeCursor == FAILURE) {
	Error("StoreCursors -> Unable to store LeftTeeCursor.");
    }

    /*
     * Bottom tee cursor used to resize windows.
     */
    Pixmap source8 = XCreateBitmapFromData(dpy, root, (char *)bottom_tee_bits, bottom_tee_width, bottom_tee_height);
    Pixmap mask8 = XCreateBitmapFromData(dpy, root, (char *)bottom_tee_mask_bits, bottom_tee_width, bottom_tee_height);
    BottomTeeCursor = XCreatePixmapCursor(
    	dpy,
	source8, mask8,
    	&fg, &bg,
	8, 15
    );	
    if (BottomTeeCursor == FAILURE) {
	Error("StoreCursors -> Unable to store BottomTeeCursor.");
    }

    /*
     * Right tee cursor used to resize windows.
     */
    Pixmap source9 = XCreateBitmapFromData(dpy, root, (char *)right_tee_bits, right_tee_width, right_tee_height);
    Pixmap mask9 = XCreateBitmapFromData(dpy, root, (char *)right_tee_mask_bits, right_tee_width, right_tee_height);
    RightTeeCursor = XCreatePixmapCursor(
    	dpy,
	source9, mask9,
    	&fg, &bg,
	15, 8
    );	
    if (RightTeeCursor == FAILURE) {
	Error("StoreCursors -> Unable to store RightTeeCursor.");
    }

    /*
     * Dot cursor used to lower windows.
     */
    Pixmap source10 = XCreateBitmapFromData(dpy, root, (char *)dot_bits, dot_width, dot_height);
    Pixmap mask10 = XCreateBitmapFromData(dpy, root, (char *)dot_mask_bits, dot_width, dot_height);
    DotCursor = XCreatePixmapCursor(
    	dpy,
	source10, mask10,
    	&fg, &bg,
	8, 8
    );	
    if (DotCursor == FAILURE) {
	Error("StoreCursors -> Unable to store DotCursor.");
    }

    /*
     * Circle cursor used to raise windows.
     */
    Pixmap source11 = XCreateBitmapFromData(dpy, root, (char *)circle_bits, circle_width, circle_height);
    Pixmap mask11 = XCreateBitmapFromData(dpy, root, (char *)circle_mask_bits, circle_width, circle_height);
    CircleCursor = XCreatePixmapCursor(
    	dpy,
	source11, mask11,
    	&fg, &bg,
	8, 8
    );	
    if (CircleCursor == FAILURE) {
	Error("StoreCursors -> Unable to store CircleCursor.");
    }

    /*
     * Text cursor used in icons.
     */
    Pixmap source12 = XCreateBitmapFromData(dpy, root, (char *)xterm_bits, xterm_width, xterm_height);
    Pixmap mask12 = XCreateBitmapFromData(dpy, root, (char *)xterm_mask_bits, xterm_width, xterm_height);
    TextCursor = XCreatePixmapCursor(
    	dpy,
	source12, mask12,
    	&fg, &bg,
	8, 8
    );	
    if (TextCursor == FAILURE) {
	Error("StoreCursors -> Unable to store TextCursor.");
    }

    /*
     * Icon cursor used to iconify windows.
     */
    Pixmap source13 = XCreateBitmapFromData(dpy, root, (char *)icon_bits, icon_width, icon_height);
    Pixmap mask13 = XCreateBitmapFromData(dpy, root, (char *)icon_mask_bits, icon_width, icon_height);
    IconCursor = XCreatePixmapCursor(
    	dpy,
	source13, mask13,
    	&fg, &bg,
	8, 8
    );	
    if (IconCursor == FAILURE) {
	Error("StoreCursors -> Unable to store IconCursor.");
    }
}
