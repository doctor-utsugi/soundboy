#!/usr/bin/make -f

include dpf/Makefile.base.mk

all: plugins

plugins:
	$(MAKE) all -C plugins/Fourbit

windows:
	$(MAKE) all -C plugins/Fourbit \
		CC=x86_64-w64-mingw32-gcc-posix \
		CXX=x86_64-w64-mingw32-g++-posix \
		AR=x86_64-w64-mingw32-ar \
		WINDRES=x86_64-w64-mingw32-windres

clean:
	$(MAKE) clean -C dpf/dgl
	$(MAKE) clean -C plugins/Fourbit
	rm -rf bin build

.PHONY: plugins windows
