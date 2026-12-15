#!/bin/sh
set -eu

project_directory=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec sh "$project_directory/../scripts/build-saver-package.sh" \
	"$project_directory" Confetti confetti_screensaver 1.0.0 \
	"CodexBar-inspired confetti screen saver" publish 2
