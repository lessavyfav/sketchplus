#!/usr/bin/env bash
# Blackfin bfin-elf cross toolchain: binutils 2.40 + GCC 13.3.0 (C only, libgcc), as hundekraft's SDK expects.
set -euo pipefail
SRC=/home/claude/tc/src
PREFIX=/home/claude/tc/bfin
J=2
export PATH="$PREFIX/bin:$PATH"
mkdir -p "$PREFIX" /home/claude/tc/b-binutils /home/claude/tc/b-gcc
if [[ ! -x "$PREFIX/bin/bfin-elf-as" ]]; then
  cd /home/claude/tc/b-binutils
  "$SRC/binutils/configure" --target=bfin-elf --prefix="$PREFIX" --disable-nls --disable-werror \
     --disable-gdb --disable-gdbserver --disable-sim --disable-gprofng --disable-libdecnumber --disable-readline
  mkdir -p gas/doc ld bfd/doc; make -j$J MAKEINFO=true
  make install MAKEINFO=true
fi
if [[ ! -x "$PREFIX/bin/bfin-elf-gcc" ]] || [[ ! -f "$(bfin-elf-gcc -print-libgcc-file-name 2>/dev/null || echo /nonexistent)" ]]; then
  cd /home/claude/tc/b-gcc
  [[ -f Makefile ]] || "$SRC/gcc/configure" --target=bfin-elf --prefix="$PREFIX" --enable-languages=c \
     --without-headers --with-newlib --disable-nls --disable-shared --disable-threads --disable-libssp \
     --disable-libquadmath --disable-libgomp --disable-libatomic --disable-multilib --disable-bootstrap
  make -j$J all-gcc MAKEINFO=true
  make install-gcc MAKEINFO=true
  make -j$J all-target-libgcc
  make install-target-libgcc
fi
bfin-elf-gcc --version | head -1
bfin-elf-ld --version | head -1
echo TOOLCHAIN_OK
