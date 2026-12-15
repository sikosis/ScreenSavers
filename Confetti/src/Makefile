NAME = Confetti
TARGET_DIR = .
TYPE = SHARED
SRCS = Confetti.cpp
LIBS = be screensaver $(STDCPPLIBS)
SYSTEM_INCLUDE_PATHS = $(shell findpaths B_FIND_PATH_HEADERS_DIRECTORY)/os/add-ons/screen_saver
WARNINGS = ALL
COMPILER_FLAGS = -std=c++17

DEVEL_DIRECTORY := $(shell findpaths -r "makefile_engine" B_FIND_PATH_DEVELOP_DIRECTORY)
include $(DEVEL_DIRECTORY)/etc/makefile-engine

.PHONY: install
install:: Confetti
	mkdir -p "$(HOME)/config/non-packaged/add-ons/Screen Savers"
	@dir="$(HOME)/config/non-packaged/add-ons/Screen Savers"; \
	tmp=$$(mktemp -d "$$dir/.confetti-install.XXXXXX") && \
	cp Confetti "$$tmp/Confetti" && \
	mv -f "$$tmp/Confetti" "$$dir/Confetti" && rmdir "$$tmp"
