# Copyright 1985, Massachusetts Institute of Technology

INCLUDES= -I../include
DESTDIR = /usr/bin
CFLAGS = -O -std=c89 -D_DEFAULT_SOURCE -g -fsanitize=address -fno-omit-frame-pointer $(INCLUDES)

.SUFFIXES: .o .h .c .a

####	Maintainance keys    #####

all: xnwm

install:
	install -s xnwm ${DESTDIR}

clean: 
	rm -f  *.CKP *.BAK core *~ *.o xnwm \#*

#####     xnwm     #####

xnwm.o: wm.h extern.h
wmsubs.o: wm.h extern.h
globals.o: wm.h extern.h

xnwm: xnwm.o wmsubs.o globals.o
	cc ${CFLAGS} -o xnwm xnwm.o wmsubs.o globals.o -lasan -lX11

profiled:
	cc -p ${CFLAGS} -o profiled xnwm.c wmsubs.c globals.c -lX11

xnwmlint:
	lint -h -b -x xnwm.c wmsubs.c globals.c ../Xlib/llib-lX.ln
