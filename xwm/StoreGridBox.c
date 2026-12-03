

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	StoreGridBox - This subroutine is used by the X Window Manager (xwm)
 *	to store the vertices for the movement resize grid and box in a
 *	vertex list.
 *
 *	File:		StoreGridBox.c
 */

#ifndef lint
static char *rcsid_StoreGridBox_c = "$Header: StoreGridBox.c,v 10.3 86/02/01 16:10:17 tony Rel $";
#endif

#include "xwm.h"
#include <X11/Xlib.h>

/*
 * Store the vertices for the movement resize grid and box in a vertex list.
 */
int StoreGridBox(box, ulx, uly, lrx, lry)
    register XSegment box[];
    register int ulx;		/* Upper left X coordinate. */
    register int uly;		/* Upper left Y coordinate. */
    register int lrx;		/* Lower right X coordinate. */
    register int lry;		/* Lower right Y coordinate. */
{
    register int value;
    int third;

    /*
     * Xor box in.
     */
    box[0].x1 = ulx; box[0].y1 = uly; box[0].x2 = lrx; box[0].y2 = uly;
    box[1].x1 = lrx; box[1].y1 = uly; box[1].x2 = lrx; box[1].y2 = lry;
    box[2].x1 = lrx; box[2].y1 = lry; box[2].x2 = ulx; box[2].y2 = lry;
    box[3].x1 = ulx; box[3].y1 = lry; box[3].x2 = ulx; box[3].y2 = uly;

    /*
     * Xor grid in.
     */
    box[4].x1 = ulx; box[4].x2 = lrx;
    box[5].x1 = ulx; box[5].x2 = lrx;
    box[6].y1 = uly; box[6].y2 = lry;
    box[7].y1 = uly; box[7].y2 = lry;

    /*
     * Xor out.
     */
    box[8].x1  = ulx; box[8].y1  = uly; box[8].x2  = lrx; box[8].y2  = uly;
    box[9].x1  = lrx; box[9].y1  = uly; box[9].x2  = lrx; box[9].y2  = lry;
    box[10].x1 = lrx; box[10].y1 = lry; box[10].x2 = ulx; box[10].y2 = lry;
    box[11].x1 = ulx; box[11].y1 = lry; box[11].x2 = ulx; box[11].y2 = uly;

    /*
     * Xor grid out.
     */
    box[12].x1 = ulx; box[12].x2 = lrx;
    box[13].x1 = ulx; box[13].x2 = lrx;
    box[14].y1 = uly; box[14].y2 = lry;
    box[15].y1 = uly; box[15].y2 = lry;

    /*
     * These are the X and Y calculations for the parts of the grid that
     * are dependent the division by 3 calculations.
     */

    /*
     * Y dimension third.
     */
    third = (lry - uly) / 3;

    value = uly + third;
   
    box[4].y1 = value; 
    box[4].y2 = value; 
    box[12].y1 = value; 
    box[12].y2 = value;

    value += third;
    
    box[5].y1 = value; 
    box[5].y2 = value; 
    box[13].y1 = value; 
    box[13].y2 = value;

    /*
     * X dimension third.
     */
    third = (lrx - ulx) / 3;

    value = ulx + third;
    
    box[6].x1 = value; 
    box[6].x2 = value; 
    box[14].x1 = value; 
    box[14].x2 = value;

    value += third;
    
    box[7].x1 = value; 
    box[7].x2 = value; 
    box[15].x1 = value; 
    box[15].x2 = value;

    /*
     * Total number of vertices is 16.
     */
    return(16);
}

