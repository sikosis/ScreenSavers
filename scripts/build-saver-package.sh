#!/bin/sh
set -eu

project=$1
binary=$2
name=$3
version=$4
summary=$5
publish=$6
revision=${7:-1}
description=${8:-"$summary for Haiku."}

if [ "$(uname -s)" != Haiku ]; then
	echo "Error: packages must be built on Haiku." >&2
	exit 1
fi

for tool in findpaths getarch make package nm mktemp; do
	if ! command -v "$tool" >/dev/null 2>&1; then
		echo "Error: required command '$tool' was not found." >&2
		exit 1
	fi
done

architecture=$(getarch)
output_directory="$project/dist"
package_name="$name-$version-$revision-$architecture.hpkg"
licence_name="$name-licence"
output="$output_directory/$package_name"
if [ -e "$output" ]; then
	echo "Error: $output already exists. Use a new version or revision." >&2
	exit 1
fi

make -C "$project/tests" test
make -C "$project/src" clean
make -C "$project/src"
nm -D --defined-only "$project/src/$binary" | grep -E '[[:space:]]T[[:space:]]+instantiate_screen_saver$'

mkdir -p "$output_directory"
work=$(mktemp -d "$output_directory/.package.XXXXXX")
staging="$work/root"
trap 'rm -rf -- "$work"' EXIT
trap 'exit 1' HUP INT TERM
mkdir -p "$staging/add-ons/Screen Savers" "$staging/documentation/packages/$name" \
	"$staging/data/licenses"
cp "$project/src/$binary" "$staging/add-ons/Screen Savers/$binary"
cp "$project/README.md" "$staging/documentation/packages/$name/"

printf '%s\n' 'All rights reserved by the respective copyright holders.' \
	> "$staging/data/licenses/$licence_name"

if [ "$binary" = eSheep ]; then
	mkdir -p "$staging/data/eSheep"
	cp "$project/resources/eSheep64-walk-local.png" "$staging/data/eSheep/"
fi

cat > "$staging/.PackageInfo" <<EOF
name $name
version $version-$revision
architecture $architecture
summary "$summary"
description "$description"
vendor "Sikosis"
packager "ScreenSavers contributors"
copyrights { "ScreenSavers contributors" }
licenses { "$licence_name" }
provides { $name = $version }
requires { haiku }
EOF

package create -C "$staging" "$work/$package_name"
package list -i "$work/$package_name"
mv -n "$work/$package_name" "$output"
if [ -e "$work/$package_name" ]; then
	echo "Error: $output appeared during the build. The existing package was kept." >&2
	exit 1
fi
echo "Created $output"

if [ "$publish" = local ]; then
	echo "Built for local use. eSheep sprite redistribution rights are unverified."
elif command -v umami >/dev/null 2>&1; then
	cd "$output_directory"
	umami publish "$package_name"
else
	echo "Umami unavailable. Package saved locally."
fi
