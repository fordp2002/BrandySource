#!/bin/sh
# build_gcc_m68k.sh - builds GCC and binutils for a bare 68000 with software floating point
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
#   build_gcc_m68k.sh WORKING
#
# The result is WORKING/gcc-m68k/install/bin/m68k-elf-gcc. The downloads must have
# GNU's signature.

set -eu

GCC=gcc-15.3.0
BINUTILS=binutils-2.46.1
GNU=https://ftp.gnu.org/gnu
TOP=$(cd "$1" && pwd)/gcc-m68k
INSTALL=$TOP/install
JOBS=$(($(nproc) * 3 / 4))
CONFIGURE="--target=m68k-elf --prefix=$INSTALL --disable-nls --disable-werror"

mkdir -p "$TOP/src" "$TOP/build-binutils" "$TOP/build-gcc"
cd "$TOP/src"
wget -nv -N $GNU/gnu-keyring.gpg
for FILE in gcc/$GCC/$GCC.tar.xz binutils/$BINUTILS.tar.xz; do
	NAME=${FILE##*/}
	[ -f "$NAME" ] || wget -nv "$GNU/$FILE"
	[ -f "$NAME.sig" ] || wget -nv "$GNU/$FILE.sig"
	gpgv --keyring ./gnu-keyring.gpg "$NAME.sig" "$NAME"
done
[ -d $GCC ] || tar -xf $GCC.tar.xz
[ -d $BINUTILS ] || tar -xf $BINUTILS.tar.xz
(cd $GCC && ./contrib/download_prerequisites)

cd "$TOP/build-binutils"
[ -f Makefile ] || ../src/$BINUTILS/configure $CONFIGURE --disable-gdb --disable-sim --disable-gprofng
make -j$JOBS MAKEINFO=true
make install MAKEINFO=true

cd "$TOP/build-gcc"
PATH=$INSTALL/bin:$PATH
export PATH
[ -f Makefile ] || ../src/$GCC/configure $CONFIGURE --with-cpu=68000 --disable-multilib --enable-languages=c \
	--without-headers --disable-shared --disable-threads --disable-libssp --disable-libquadmath \
	--disable-libgomp --disable-libatomic --disable-lto
make -j$JOBS MAKEINFO=true all-gcc all-target-libgcc
make MAKEINFO=true install-gcc install-target-libgcc
echo "Made $INSTALL/bin/m68k-elf-gcc"
