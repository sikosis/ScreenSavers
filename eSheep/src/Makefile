NAME = eSheep
TARGET_DIR = .
TYPE = SHARED
APP_MIME_SIG = application/x-vnd.sikosis-eSheep
SRCS = eSheep.cpp SpriteBitmap.cpp DesktopSnapshot.cpp
LIBS = be tracker translation $(STDCPPLIBS)
SYSTEM_INCLUDE_PATHS = \
	$(shell findpaths B_FIND_PATH_HEADERS_DIRECTORY)/os/add-ons/screen_saver \
	$(shell findpaths B_FIND_PATH_HEADERS_DIRECTORY)/private/interface
WARNINGS = ALL
COMPILER_FLAGS = -std=c++17
# The ScreenSaver host supplies BScreenSaver symbols when it loads the add-on.

DEVEL_DIRECTORY := $(shell findpaths -r "makefile_engine" B_FIND_PATH_DEVELOP_DIRECTORY)
include $(DEVEL_DIRECTORY)/etc/makefile-engine

.PHONY: install
# Extend the install:: target provided by Haiku's makefile engine.
install:: eSheep
	nm -D --defined-only eSheep | grep -E '[[:space:]]T[[:space:]]+instantiate_screen_saver$$'
	mkdir -p "$(HOME)/config/non-packaged/add-ons/Screen Savers"
	cp eSheep "$(HOME)/config/non-packaged/add-ons/Screen Savers/eSheep"
	if test -f ../resources/eSheep64-walk-local.png; then \
		mkdir -p "$(HOME)/config/non-packaged/data/eSheep" && \
		cp ../resources/eSheep64-walk-local.png "$(HOME)/config/non-packaged/data/eSheep/"; \
	fi
