CC?=cc
AR?=ar
SH?=sh
CFLAGS?=-O2
CPPFLAGS?=
LDLIBS?=-lm
.PHONY: all test clean
all:
	@CC='${CC}' AR='${AR}' CFLAGS='${CFLAGS}' CPPFLAGS='${CPPFLAGS}' LDLIBS='${LDLIBS}' ${SH} build.sh all
test:
	@CC='${CC}' AR='${AR}' CFLAGS='${CFLAGS}' CPPFLAGS='${CPPFLAGS}' LDLIBS='${LDLIBS}' ${SH} build.sh test
clean:
	@${SH} build.sh clean
