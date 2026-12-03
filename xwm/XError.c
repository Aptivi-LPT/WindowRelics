

/* Copyright    Massachusetts Institute of Technology    1985	*/

/*
 * 	XError - non-fatal error reporting routine.  Called when an
 * 	X_Error packet is encountered in the input stream.
 *
 *	File:		XError.c
 */

#ifndef lint
static char *rcsid_XError_c = "$Header: XError.c,v 10.3 86/02/01 16:10:25 tony Rel $";
#endif

#include "xwm.h"
#include <X11/Xlib.h>

XError(dpy, rep)
    Display *dpy;
    XErrorEvent *rep;
{
    if (!Debug) return;
    char err_msg[256];
    XGetErrorText(dpy, rep->error_code, err_msg, sizeof(err_msg));
    fprintf(stderr, "\n");
    fprintf(stderr, "xwm: X error occured during an xwm operation.\n");
    fprintf(stderr, "     Description: '%s'\n", err_msg);
    fprintf(stderr, "     Request code: %d\n", rep->request_code);
    fprintf(stderr, "     Request minor: %d\n", rep->minor_code);
    fprintf(stderr, "     Request resource ID 0x%lx\n", rep->resourceid);
    fprintf(stderr, "     Error Serial #%d\n", rep->serial);
    fprintf(stderr, "     Current serial #%d\n", NextRequest(dpy));
    fprintf(stderr, "\n");
}
