#!/bin/sh
# build_gcc_ns32k.sh - builds GCC and binutils for a bare 32016, with a 32081 floating point unit or without
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0
#
#   build_gcc_ns32k.sh WORKING
#
# The result is WORKING/gcc-ns32k/install/bin/ns32k-pc532-netbsd-gcc. These are the last versions that have this
# CPU, which was only for NetBSD on a PC532. It is NetBSD's in name only here. The downloads must have GNU's signature.

set -eu

GCC=gcc-3.4.6
BINUTILS=binutils-2.29.1
GNU=https://ftp.gnu.org/gnu
TARGET=ns32k-pc532-netbsd
TOP=$(cd "$1" && pwd)/gcc-ns32k
INSTALL=$TOP/install
JOBS=$(($(nproc) * 3 / 4))
CONFIGURE="--target=$TARGET --prefix=$INSTALL --disable-nls"

mkdir -p "$TOP/src" "$TOP/build-binutils" "$TOP/build-gcc"
cd "$TOP/src"
wget -nv -N $GNU/gnu-keyring.gpg
for FILE in gcc/$GCC/gcc-core-3.4.6.tar.bz2 binutils/$BINUTILS.tar.xz; do
	NAME=${FILE##*/}
	[ -f "$NAME" ] || wget -nv "$GNU/$FILE"
	[ -f "$NAME.sig" ] || wget -nv "$GNU/$FILE.sig"
	gpgv --keyring ./gnu-keyring.gpg "$NAME.sig" "$NAME"
done
[ -d $GCC ] || tar -xf gcc-core-3.4.6.tar.bz2
[ -d $BINUTILS ] || tar -xf $BINUTILS.tar.xz

# Code for a 32016 and 32081 unless told otherwise, instead of a 32532 and 32381. The 32081 itself stops at a NaN,
# and arch/ns32016/float.c then gives the answer of the later chip, whose comparisons have a flag for one. So
# the compiler must look at that flag for the 32081 too.
TARGET_FILE=$GCC/gcc/config/ns32k/netbsd.h
grep -q 'TARGET_DEFAULT (MASK_32081' $TARGET_FILE || sed -i -e '/^#define TARGET_DEFAULT/,/MASK_MULT_ADD)/c\
#define TARGET_DEFAULT (MASK_32081 | MASK_NO_SB | MASK_NO_BITFIELD | MASK_IEEE_COMPARE)' \
	$TARGET_FILE
grep -q 'TARGET_DEFAULT (MASK_32081' $TARGET_FILE

# Its branches do that, but not its instructions that set a register if one number is less than another, or the same.
# A number that is not less has already given 0, and MOVQ keeps the flags. (The file "NOTES" there says which are set.)
MD=$GCC/gcc/config/ns32k/ns32k.md
if ! grep -q 'bls 0f' $MD; then
	for CONDITION in lt le; do
		sed -i -e "/^(define_insn \"\*\?s$CONDITION\(hi\|qi\)\?\"/,/^\$/{
s/\"=r<\"/\"=r\"/
s/\"\(s$CONDITION\)\([bwd]\) %0\")/\"* return cc_prev_status.flags \& CC_UNORD ? \\\\\"\1\2 %0\\\\\\\\;bls 0f\\\\\\\\;movq\2 0,%0\\\\\\\\;0:\\\\\" : \\\\\"\1\2 %0\\\\\";\")/
}" $MD
	done
fi
test $(grep -c 'bls 0f' $MD) = 6

# Five instructions cannot push their result, but did not say so. A value then went missing between a function's arguments.
grep -q 'not_push_operand' $MD || perl -0pi -e '
s/(\[\(set \(match_operand:DI 0 )"nonimmediate_operand" ("=ro"\)\n\t\((?:plus|minus|neg):DI )/$1"not_push_operand" $2/g;
s/(\(define_insn "\*extract_bytes"\n  \[\(set \(match_operand:SI 0 )"nonimmediate_operand"/$1"not_push_operand"/;
s/(\(define_insn "umulsidi3"\n  \[\(set \(match_operand:DI 0 )"nonimmediate_operand"/$1"not_push_operand"/' $MD
test $(grep -c 'not_push_operand' $MD) = 5

# The negation of a 64-bit number is three instructions. The first could overwrite the address of the number, or half of it.
grep -q '"=ro,&ro"' $MD || perl -0pi -e '
s/"=ro"(\)\n\t\(neg:DI \(match_operand:DI 1 "nonimmediate_operand" )"ro"/"=ro,&ro"$1"0,ro"/' $MD
test $(grep -c '"=ro,&ro"' $MD) = 1
if ! grep -q 'not_push_operand' $GCC/gcc/config/ns32k/ns32k.c; then
	echo 'extern int not_push_operand (rtx, enum machine_mode);' >> $GCC/gcc/config/ns32k/ns32k-protos.h
	cat >> $GCC/gcc/config/ns32k/ns32k.c <<'C_END'

int
not_push_operand (rtx op, enum machine_mode mode)
{
  return nonimmediate_operand (op, mode) && ! push_operand (op, mode);
}
C_END
fi

# Copying a float or a double could use a floating point register even without a 32081, and the compiler then gave up.
# So there is now one instruction for each case. The new one is the same but for its registers.
grep -q 'movsf_soft' $MD || perl -0pi -e '
for my $m ("df", "sf")
{
	s/\(define_insn "mov$m"\n(  \[\(set .*?\n\t.*?\)\]\n)  ""\n(.*?\n\}"\)\n)/my ($set, $code) = ($1, $2);
		my $soft = $set; $soft =~ s!"=[lf]rm<"!"=rm<"!; $soft =~ s!"[lf]Fg"!"Fg"!;
		my $any = $set; $any =~ s! "[^"]*"\)! "")!g;
		"(define_expand \"mov$m\"\n$any  \"\"\n  \"\")\n\n"
		. "(define_insn \"*mov${m}_fpu\"\n$set  \"TARGET_32081\"\n$code\n"
		. "(define_insn \"*mov${m}_soft\"\n$soft  \"! TARGET_32081\"\n$code"/se;
}' $MD
test $(grep -c 'mov[ds]f_\(soft\|fpu\)' $MD) = 4

# Its multiplication and division in software rounded an answer that is too small for all its digits twice
FP=$GCC/gcc/config/fp-bit.c
grep -q 'high |= 1;	/' $FP || perl -0pi -e '
s/  if \(!ROUND_TOWARDS_ZERO && \(high & GARDMASK\) == GARDMSB\)\n    \{.*?\n    \}\n/  if (low)\n    high |= 1;\t\/* pack_d does all the rounding *\/\n/s;
s/    if \(!ROUND_TOWARDS_ZERO && \(quotient & GARDMASK\) == GARDMSB\)\n      \{.*?\n      \}\n/    if (numerator)\n      quotient |= 1;\n/s' $FP
test $(grep -c 'ROUND_TOWARDS_ZERO &&\|quotient |= 1;\|high |= 1;	/' $FP) = 2

# It put a sign extension before an addition instead of after it, as if a 16-bit number could not overflow
COMBINE=$GCC/gcc/combine.c
grep -q 'if (0 && (code == PLUS' $COMBINE || perl -0pi -e '
s/if \(\(code == PLUS \|\| code == MINUS \|\| code == MULT\)(\n      && GET_CODE \(XEXP \(x, 0\)\) == ASHIFTRT\n)/if (0 && (code == PLUS || code == MINUS || code == MULT)$1/' $COMBINE
test $(grep -c 'if (0 && (code == PLUS' $COMBINE) = 1

# For a 64-bit product of 32-bit numbers it looked at the wrong one of two types to see whether they are signed
EXPR=$GCC/gcc/expr.c
grep -q 'this_optab == umul_widen_optab);' $EXPR || perl -0pi -e '
s/(htem = expand_mult_highpart_adjust \(innermode,\n[^;]*?)unsignedp\);/$1this_optab == umul_widen_optab);/' $EXPR
test $(grep -c 'this_optab == umul_widen_optab);' $EXPR) = 1

# Its library is to have floating point in software too, for what arch/ns32016/float.c does
RULES=$GCC/gcc/config/ns32k/t-ns32k
grep -q '^FPBIT' $RULES || cat >> $RULES <<'RULES_END'

FPBIT = fp-bit.c
DPBIT = dp-bit.c

dp-bit.c: $(srcdir)/config/fp-bit.c
	cat $(srcdir)/config/fp-bit.c > dp-bit.c

fp-bit.c: $(srcdir)/config/fp-bit.c
	echo '#define FLOAT' > fp-bit.c
	cat $(srcdir)/config/fp-bit.c >> fp-bit.c
RULES_END

# A second library for machines without a 32081, for -msoft-float: there a function gives a double in R0 and R1
grep -q '^MULTILIB' $RULES || cat >> $RULES <<'RULES_END'

MULTILIB_OPTIONS = msoft-float
MULTILIB_DIRNAMES = soft-float
LIBGCC = stmp-multilib
INSTALL_LIBGCC = install-multilib
RULES_END

cd "$TOP/build-binutils"
[ -f Makefile ] || CC="gcc -std=gnu99 -w" ../src/$BINUTILS/configure $CONFIGURE --enable-obsolete --disable-werror \
	--disable-gdb --disable-sim --disable-gprof
make -j$JOBS MAKEINFO=true
make install MAKEINFO=true

# GCC's own stddef.h looks for this header of NetBSD's. Without it, it uses its own types.
mkdir -p "$INSTALL/$TARGET/sys-include/machine"
: > "$INSTALL/$TARGET/sys-include/machine/ansi.h"

# The source is of 2006, so today's compiler must be told to accept the C of then
cd "$TOP/build-gcc"
PATH=$INSTALL/bin:$PATH
CC="gcc -std=gnu89 -fgnu89-inline -fcommon -w -O1 -U_FORTIFY_SOURCE -fno-strict-aliasing -fwrapv"
CC="$CC -Wno-implicit-function-declaration -Wno-implicit-int -Wno-int-conversion -Wno-incompatible-pointer-types"
export PATH CC
[ -f Makefile ] || ../src/$GCC/configure $CONFIGURE --build=x86_64-pc-linux-gnu --host=x86_64-pc-linux-gnu \
	--enable-languages=c --disable-shared --disable-threads --with-newlib --with-gnu-as --with-gnu-ld
# One made before there was a second library does not see that it is wanted
grep -q msoft-float gcc/Makefile 2>/dev/null || rm -rf gcc
make -j$JOBS MAKEINFO=true all-gcc
make MAKEINFO=true install-gcc
echo "Made $INSTALL/bin/$TARGET-gcc"
