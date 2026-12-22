#!/bin/sh
# build_plugin.sh - builds the ARM Evaluation System plug-in with the ARM2's MUL and MLA
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
#   build_plugin.sh VERSION WORKING BUILD
#
# VERSION is the installed Beebium's, such as 0.27.0. WORKING holds a clone of Beebium with the
# tag for that version. The plug-in goes in WORKING/beebium-extensions, for Beebium's
# --extension-dir. It is Beebium's own copy of the plug-in, AESulator, with
# patches/beebium-aes-multiply.patch applied, as a plug-in must match its Beebium.

set -eu

PATCHES=$(cd "$(dirname "$0")/../patches" && pwd)
VERSION=$1
WORKING=$(cd "$2" && pwd)
mkdir -p "$3"
BUILD=$(cd "$3" && pwd)
NAME=acorn-aes-coprocessor
API=${BEEBIUM_LIB:-/opt/beebium/lib}
SOURCE=$BUILD/beebium-$VERSION
OUTPUT=$WORKING/beebium-extensions/$NAME

if [ ! -f "$SOURCE/.patched" ]; then
	mkdir -p "$SOURCE"
	git -C "$WORKING/beebium" archive "v$VERSION" src | tar -x -C "$SOURCE"
	patch --batch -p1 -d "$SOURCE" < "$PATCHES/beebium-aes-multiply.patch"
	touch "$SOURCE/.patched"
fi

PLUGIN=$SOURCE/src/extensions/$NAME
CORE=$SOURCE/src/core
AES_VERSION=$(sed -n 's/^ *"version": "\(.*\)",/\1/p' "$PLUGIN/manifest.json")

g++ -std=c++20 -O2 -fPIC -shared -fvisibility=hidden -fvisibility-inlines-hidden \
	-DAES_VERSION="\"$AES_VERSION\"" -I"$PLUGIN" -I"$CORE/include" -I"$CORE/extension-api/include" \
	"$PLUGIN"/*.cpp "$PLUGIN"/beebium/*.cpp "$CORE/src/TubeUla.cpp" \
	"$CORE/extension-api/PluginAbiVersion.cpp" -L"$API" -Wl,--no-undefined -Wl,--no-as-needed -lbeebium_extension_api -Wl,--as-needed -o "$BUILD/$NAME.so"

mkdir -p "$OUTPUT/roms"
cp "$PLUGIN/manifest.json" "$OUTPUT/"
cp "$PLUGIN"/roms/*.rom "$OUTPUT/roms/"
mv "$BUILD/$NAME.so" "$OUTPUT/"
echo "Made $OUTPUT"
