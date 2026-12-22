#!/bin/sh
# fetch.sh - gets the other projects that BrandySource is built from
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
#   fetch.sh WORKING BEEBIUM_VERSION
#
# Clones them into WORKING at the versions BrandySource was tested with, applies the changes to
# Matrix Brandy, and builds the ARM compiler. A clone that is already there is left as it is.

set -eu

PATCHES=$(cd "$(dirname "$0")/../patches" && pwd)
mkdir -p "$1"
WORKING=$(cd "$1" && pwd)
BEEBIUM_TAG=v$2
GCC_COMMIT=17d30b1502d341817596df4c30747947b4dc0ac9
MOIRA_COMMIT=990e3d574a12bfed5d8c8a7868ca9afb371a2824
BRANDY_COMMIT=737d89583e2faf77bccbf1038ccf12f454518a48

if [ ! -e "$WORKING/gcc-apcs26" ]; then
	git clone https://github.com/acorn-playground/gcc-apcs26 "$WORKING/gcc-apcs26"
	git -C "$WORKING/gcc-apcs26" checkout --quiet --detach "$GCC_COMMIT"
fi
if [ ! -x "$WORKING/gcc-apcs26/install/bin/gcc" ]; then
	"$WORKING/gcc-apcs26/build.sh"
fi

if [ ! -e "$WORKING/MatrixBrandy" ]; then
	git clone https://github.com/stardot/MatrixBrandy "$WORKING/MatrixBrandy"
	git -C "$WORKING/MatrixBrandy" checkout --quiet -b tube-copro "$BRANDY_COMMIT"
	git -C "$WORKING/MatrixBrandy" apply "$PATCHES/MatrixBrandy.patch"
fi
if ! grep -q TARGET_TUBE "$WORKING/MatrixBrandy/src/target.h"; then
	echo "$WORKING/MatrixBrandy is without BrandySource's changes: apply patches/MatrixBrandy.patch" >&2
	exit 1
fi

if [ ! -e "$WORKING/Moira" ]; then
	git clone https://github.com/dirkwhoffmann/Moira "$WORKING/Moira"
	git -C "$WORKING/Moira" checkout --quiet --detach "$MOIRA_COMMIT"
fi

if [ ! -e "$WORKING/beebium" ]; then
	git clone --depth 1 --branch "$BEEBIUM_TAG" https://github.com/rob-smallshire/beebium "$WORKING/beebium"
elif ! git -C "$WORKING/beebium" rev-parse --quiet --verify "$BEEBIUM_TAG^{commit}" > /dev/null; then
	git -C "$WORKING/beebium" fetch --depth 1 origin tag "$BEEBIUM_TAG"
fi
echo "All in $WORKING"
