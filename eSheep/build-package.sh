#!/bin/sh
set -eu

project_directory=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec sh "$project_directory/../scripts/build-saver-package.sh" \
	"$project_directory" eSheep esheep_screensaver 0.1 \
	"Animated desktop sheep screen saver" local
