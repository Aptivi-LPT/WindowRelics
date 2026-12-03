

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 *	StoreZap - This subroutine is used by the X Window Manager (xwm)
 *	to store the vertices for the iconify, uniconify zap.
 *
 *	File:		StoreZap.c
 */

#ifndef lint
static char *rcsid_StoreZap_c = "$Header: StoreZap.c,v 10.3 86/02/01 16:10:21 tony Rel $";
#endif

#include "xwm.h"
#include <X11/Xlib.h>

/*
 * Store the vertices for the zap effect.
 */
int StoreZap(zap, ulx_1, uly_1, lrx_1, lry_1, ulx_2, uly_2, lrx_2, lry_2)
    register XSegment zap[];
    int ulx_1;		/* From window, upper left X coordinate. */
    int uly_1;		/* From window, upper left Y coordinate. */
    int lrx_1;		/* From window, lower right X coordinate. */
    int lry_1;		/* From window, lower right Y coordinate. */
    int ulx_2;		/* To window, upper left X coordinate. */
    int uly_2;		/* To window, upper left Y coordinate. */
    int lrx_2;		/* To window, lower right X coordinate. */
    int lry_2;		/* To window, lower right Y coordinate. */
{

    /*
     * Xor in.
     */
    zap[0].x1 = ulx_1;	zap[0].y1 = uly_1;
    zap[0].x2 = ulx_2;	zap[0].y2 = uly_2;
    zap[1].x1 = lrx_1;	zap[1].y1 = uly_1;
    zap[1].x2 = lrx_2;	zap[1].y2 = uly_2;
    zap[2].x1 = lrx_1;	zap[2].y1 = lry_1;
    zap[2].x2 = lrx_2;	zap[2].y2 = lry_2;
    zap[3].x1 = ulx_1;	zap[3].y1 = lry_1;
    zap[3].x2 = ulx_2;	zap[3].y2 = lry_2;

    /*
     * Xor out.
     */
    zap[4].x1 = ulx_1;	zap[4].y1 = uly_1;
    zap[4].x2 = ulx_2;	zap[4].y2 = uly_2;
    zap[5].x1 = lrx_1;	zap[5].y1 = uly_1;
    zap[5].x2 = lrx_2;	zap[5].y2 = uly_2;
    zap[6].x1 = lrx_1;	zap[6].y1 = lry_1;
    zap[6].x2 = lrx_2;	zap[6].y2 = lry_2;
    zap[7].x1 = ulx_1;	zap[7].y1 = lry_1;
    zap[7].x2 = ulx_2;	zap[7].y2 = lry_2;

    /*
     * Total number of vertices is 16.
     */
    return(8);
}
