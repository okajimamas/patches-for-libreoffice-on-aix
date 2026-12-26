# Source this before configuring or building. Set the first four variables for your machine.
export LO_ROOT=${LO_ROOT:-/build/lo}                      # work directory: core, obj, dl, tmp, ...
export LLVM_DIR=${LLVM_DIR:-/opt/llvm-22}                 # Clang and the LLVM tools
export LIBCXX_DIR=${LIBCXX_DIR:-/build/libcxx-22}         # libc++, libc++abi and libunwind for AIX
export DEPS_DIR=${DEPS_DIR:-/opt/ffdeps}                  # GTK3, cairo, pango, libepoxy and X11 libraries

export PATH=$LO_ROOT/tools/bin:/opt/freeware/bin:/usr/bin:/bin
export OBJECT_MODE=64
export TMPDIR=$LO_ROOT/tmp
export CONFIG_SHELL=/opt/freeware/bin/bash
export SHELL=/opt/freeware/bin/bash
export CC=lo-clang CXX=lo-clang++
export AR=$LLVM_DIR/bin/llvm-ar NM=$LLVM_DIR/bin/llvm-nm RANLIB=$LLVM_DIR/bin/llvm-ranlib
export STRIP=$LLVM_DIR/bin/llvm-strip OBJDUMP=$LLVM_DIR/bin/llvm-objdump
export AIX_EXTRA_LIBPATH=$LIBCXX_DIR/lib:$DEPS_DIR/lib:/opt/freeware/lib64:/opt/freeware/lib
export AIX_X11_PREFIX=$DEPS_DIR
export PKG_CONFIG_PATH=$DEPS_DIR/lib/pkgconfig:$DEPS_DIR/share/pkgconfig
# the OpenSSL of AIX itself; it has no .pc file
export OPENSSL_CFLAGS=" " OPENSSL_LIBS="-L/usr/lib -lssl -lcrypto"
unset LIBPATH LD_LIBRARY_PATH
