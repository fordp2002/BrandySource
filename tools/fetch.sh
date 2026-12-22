#!/bin/sh
# fetch.sh - gets the other projects that BrandySource is built from
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
#   fetch.sh WORKING BEEBIUM_VERSION
#
# Clones them into WORKING at the versions BrandySource was tested with, applies the changes to
# Matrix Brandy, and builds the ARM2's compiler. For the Raspberry Pi it gets Ubuntu's ARM compiler, without
# installing it, PiTubeDirect and the CPU emulator Unicorn. What is already there is left as it is.

set -eu

PATCHES=$(cd "$(dirname "$0")/../patches" && pwd)
mkdir -p "$1"
WORKING=$(cd "$1" && pwd)
BEEBIUM_TAG=v$2
GCC_COMMIT=17d30b1502d341817596df4c30747947b4dc0ac9
MOIRA_COMMIT=990e3d574a12bfed5d8c8a7868ca9afb371a2824
PITUBEDIRECT_URL=https://github.com/hoglet67/PiTubeDirect/releases/download/indigo-beta1/PiTubeDirect_Indigo_beta1.zip
PITUBEDIRECT_SHA256=8b5c8d8106974f2bbcab4ae4232fd61efc3e52536689c6054e28aee6e85c1c8f
UNICORN_URL=https://files.pythonhosted.org/packages/e7/df/ded5e3684c2d7600b30cc8a7530277b8cb36644a1a9d34cade7ebb45604c/unicorn-2.1.4-cp37-abi3-manylinux_2_17_x86_64.manylinux2014_x86_64.whl
UNICORN_SHA256=9d6e6dea140560de4ebd8446661f7ef84a357d428c14a3ef09dacd306ec8c239
BRANDY_COMMIT=737d89583e2faf77bccbf1038ccf12f454518a48

# download URL SHA256 FILE - gets a file, and stops if it is not the one expected
download()
{
	curl --fail --silent --show-error --location --output "$3" "$1"
	echo "$2  $3" | sha256sum --check --quiet
}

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

# For PiTubeDirect. Each is made under another name first, so that one which failed is not taken for complete.
if [ ! -e "$WORKING/gcc-arm-none-eabi" ]; then
	if command -v apt-get > /dev/null; then
		mkdir -p "$WORKING/gcc-arm-none-eabi.new"
		(
			cd "$WORKING/gcc-arm-none-eabi.new"
			apt-get download gcc-arm-none-eabi binutils-arm-none-eabi
			for package in *.deb; do
				dpkg -x "$package" install
			done
		)
		mv "$WORKING/gcc-arm-none-eabi.new" "$WORKING/gcc-arm-none-eabi"
	else
		echo "Without apt-get, install arm-none-eabi-gcc yourself for CPU=pinative, and give TOOLS=arm-none-eabi-" >&2
	fi
fi

if [ ! -e "$WORKING/PiTubeDirect-indigo-beta1" ]; then
	mkdir -p "$WORKING/PiTubeDirect-indigo-beta1.new"
	download "$PITUBEDIRECT_URL" "$PITUBEDIRECT_SHA256" "$WORKING/PiTubeDirect-indigo-beta1.zip"
	python3 -m zipfile -e "$WORKING/PiTubeDirect-indigo-beta1.zip" "$WORKING/PiTubeDirect-indigo-beta1.new"
	mv "$WORKING/PiTubeDirect-indigo-beta1.new" "$WORKING/PiTubeDirect-indigo-beta1"
fi

if [ ! -e "$WORKING/unicorn" ] && [ "$(uname -m)" = x86_64 ]; then
	mkdir -p "$WORKING/unicorn.new"
	download "$UNICORN_URL" "$UNICORN_SHA256" "$WORKING/unicorn-2.1.4.zip"
	python3 -m zipfile -e "$WORKING/unicorn-2.1.4.zip" "$WORKING/unicorn.new"
	mv "$WORKING/unicorn.new" "$WORKING/unicorn"
fi
echo "All in $WORKING"
