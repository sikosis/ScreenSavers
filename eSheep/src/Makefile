NAME = eSheep
TARGET_DIR = .
TYPE = SHARED
APP_MIME_SIG = application/x-vnd.sikosis-eSheep
SRCS = eSheep.cpp
LIBS = be translation $(STDCPPLIBS)
SYSTEM_INCLUDE_PATHS = \
	$(shell findpaths B_FIND_PATH_HEADERS_DIRECTORY)/os/add-ons/screen_saver
WARNINGS = ALL
COMPILER_FLAGS = -std=c++17

DEVEL_DIRECTORY := $(shell findpaths -r "makefile_engine" B_FIND_PATH_DEVELOP_DIRECTORY)
include $(DEVEL_DIRECTORY)/etc/makefile-engine
