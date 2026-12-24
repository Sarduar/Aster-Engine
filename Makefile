# GNU make entry point. BSD make users can run: bmake -f Makefile.bsd.
CC ?= cc
AR ?= ar
SH ?= sh
CFLAGS ?= -O2
CPPFLAGS ?=
LDLIBS ?= -lm

.PHONY: all optimized test test-core test-public test-output test-addons test-oom output bundle engine test-bundle clean help

all:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh all

# Opt-in native optimisation build; the default remains conservative -O2.
optimized:
	@CC='$(CC)' AR='$(AR)' CFLAGS='-O3' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh all

test:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh test

test-core:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh test-core

test-public:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh test-public

test-output:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh test-output

test-addons:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh test-addons


test-oom:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh test-oom

output:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh output

bundle engine:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh bundle

test-bundle:
	@CC='$(CC)' AR='$(AR)' CFLAGS='$(CFLAGS)' CPPFLAGS='$(CPPFLAGS)' LDLIBS='$(LDLIBS)' $(SH) tools/build.sh test-bundle




clean:
	@$(SH) tools/build.sh clean

help:
	@$(SH) tools/build.sh help
