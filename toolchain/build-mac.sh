#!/usr/bin/env bash
# Blackfin bfin-elf cross toolchain for macOS (Apple Silicon): binutils 2.40 + GCC 13.3.0 (C only, libgcc),
# as hundekraft's kennel SDK expects. Mac port of Sketch+'s toolchain/build.sh.
# GMP/MPFR/MPC are built first into deps/ because GCC 13's in-tree GMP 6.2.1 breaks on arm64 macOS.
set -euo pipefail
TC="$(cd "$(dirname "$0")" && pwd)"
SRC="$TC/src"; PREFIX="$TC/bfin"; DEPS="$TC/deps"; J="$(sysctl -n hw.ncpu)"
export PATH="$PREFIX/bin:$PATH"
mkdir -p "$SRC" "$PREFIX" "$DEPS" "$TC/b-binutils" "$TC/b-gcc" "$TC/b-deps"

fetch() { # url
  local f="$SRC/$(basename "$1")"
  [[ -f "$f" ]] || curl -fL --retry 3 -o "$f.part" "$1" && { [[ -f "$f" ]] || mv "$f.part" "$f"; }
  local d="${f%.tar.*}"; [[ -d "$d" ]] || tar -xzf "$f" -C "$SRC"
}
fetch https://ftp.gnu.org/gnu/binutils/binutils-2.40.tar.gz
fetch https://ftp.gnu.org/gnu/gcc/gcc-13.3.0/gcc-13.3.0.tar.gz
fetch https://ftp.gnu.org/gnu/gmp/gmp-6.3.0.tar.gz
fetch https://ftp.gnu.org/gnu/mpfr/mpfr-4.2.1.tar.gz
fetch https://ftp.gnu.org/gnu/mpc/mpc-1.3.1.tar.gz

if [[ ! -f "$DEPS/lib/libmpc.a" ]]; then
  for p in gmp-6.3.0 mpfr-4.2.1 mpc-1.3.1; do
    rm -rf "$TC/b-deps/$p"; mkdir -p "$TC/b-deps/$p"; cd "$TC/b-deps/$p"
    extra=""; [[ $p != gmp* ]] && extra="--with-gmp=$DEPS"; [[ $p == mpc* ]] && extra="$extra --with-mpfr=$DEPS"
    "$SRC/$p/configure" --prefix="$DEPS" --disable-shared --enable-static $extra
    make -j"$J" && make install
  done
fi

if [[ ! -x "$PREFIX/bin/bfin-elf-as" ]]; then
  cd "$TC/b-binutils"
  "$SRC/binutils-2.40/configure" --target=bfin-elf --prefix="$PREFIX" --disable-nls --disable-werror \
     --disable-gdb --disable-gdbserver --disable-sim --disable-gprofng --disable-libdecnumber --disable-readline --with-system-zlib
  mkdir -p gas/doc ld bfd/doc; make -j"$J" MAKEINFO=true
  make install MAKEINFO=true
fi

if [[ ! -x "$PREFIX/bin/bfin-elf-gcc" ]] || [[ ! -f "$(bfin-elf-gcc -print-libgcc-file-name 2>/dev/null || echo /nonexistent)" ]]; then
  cd "$TC/b-gcc"
  [[ -f Makefile ]] || "$SRC/gcc-13.3.0/configure" --target=bfin-elf --prefix="$PREFIX" --enable-languages=c \
     --without-headers --with-newlib --disable-nls --disable-shared --disable-threads --disable-libssp \
     --disable-libquadmath --disable-libgomp --disable-libatomic --disable-multilib --disable-bootstrap \
     --with-gmp="$DEPS" --with-mpfr="$DEPS" --with-mpc="$DEPS" --without-isl --without-zstd --with-system-zlib
  make -j"$J" all-gcc MAKEINFO=true
  make install-gcc MAKEINFO=true
  make -j"$J" all-target-libgcc
  make install-target-libgcc
fi
bfin-elf-gcc --version | head -1
bfin-elf-ld --version | head -1
echo TOOLCHAIN_OK
