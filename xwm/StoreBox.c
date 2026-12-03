

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	StoreBox - This subroutine is used by the X Window Manager (xwm)
 *	to store the vertices for the resize / movement box in a vertex list.
 *
 *	File:		StoreBox.c
 */

#ifndef lint
static char *rcsid_StoreBox_c = "$Header: StoreBox.c,v 10.3 86/02/01 16:10:07 tony Rel $";
#endif

#include "xwm.h"
#include <X11/Xlib.h>

/*
 * Store the vertices for the resize movement box in a vertex list.
 */
int StoreBox(box, ulx, uly, lrx, lry)
    register XSegment box[];
    register int ulx;		/* Upper left X coordinate. */
    register int uly;		/* Upper left Y coordinate. */
    register int lrx;		/* Lower right X coordinate. */
    register int lry;		/* Lower right Y coordinate. */
{
    /*
     * Xor in.
     */
    box[0].x1 = ulx; box[0].y1 = uly; box[0].x2 = lrx; box[0].y2 = uly;
    box[1].x1 = lrx; box[1].y1 = uly; box[1].x2 = lrx; box[1].y2 = lry;
    box[2].x1 = lrx; box[2].y1 = lry; box[2].x2 = ulx; box[2].y2 = lry;
    box[3].x1 = ulx; box[3].y1 = lry; box[3].x2 = ulx; box[3].y2 = uly;

    /*
     * Xor out.
     */
    box[4] = box[0];
    box[5] = box[1];
    box[6] = box[2];
    box[7] = box[3];

    /*
     * Total number of vertices is 8.
     */
    return(8);
}

