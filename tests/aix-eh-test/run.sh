#!/bin/sh
# Builds and runs the tests in several link variants. Everything is written to $OUT.
# AIX:   sh run.sh
# Linux: sh run.sh            (clang with libc++)   or  STDLIB=gnu sh run.sh
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:-/tmp/lo-eh-test.$$}
mkdir -p "$OUT" || exit 2
if [ "$(uname -s)" = AIX ]; then
    LLVM=${LLVM:-/opt/llvm-22}
    LIBCXX=${LIBCXX:-/build/libcxx-22}
    CXX=${CXX:-$LLVM/bin/clang++}
    CF="-m64 -std=c++20 -O2 -D__LIBC_NO_CPP_MATH_OVERLOADS__ -nostdinc++ -isystem $LIBCXX/include/c++/v1"
    LF="-m64 -L$LIBCXX/lib -Wl,-blibpath:$LIBCXX/lib:/usr/lib:/lib -Wl,-bbigtoc"
    LL="-lc++ -lc++abi -lunwind -lpthread"
    VARIANTS="plain hidden brtl"
else
    CXX=${CXX:-clang++}
    CF="-std=c++20 -O2 -fPIC"
    LF=""
    LL="-lpthread -ldl"
    if [ "$STDLIB" != gnu ]; then
        CF="$CF -stdlib=libc++"
        LF="-stdlib=libc++"
        LL="-lc++abi $LL"
    fi
    VARIANTS="plain hidden"
fi
"$CXX" --version | head -1
rc=0
for v in $VARIANTS; do
    d=$OUT/$v
    mkdir -p "$d" || exit 2
    cf=$CF; lf=$LF
    case $v in
        hidden) cf="$cf -fvisibility=hidden -fvisibility-inlines-hidden" ;; # as LibreOffice builds
        brtl) lf="$lf -Wl,-brtl" ;;                                       # run-time linking
    esac
    # Link liba by path on both systems; the loader then finds it by that path.
    if ! { "$CXX" $cf -c "$HERE/liba.cxx" -o "$d/liba.o" &&
           "$CXX" $cf -c "$HERE/libb.cxx" -o "$d/libb.o" &&
           "$CXX" $cf -c "$HERE/main.cxx" -o "$d/main.o" &&
           "$CXX" $lf -shared -o "$d/liba.so" "$d/liba.o" $LL &&
           "$CXX" $lf -shared -o "$d/libb.so" "$d/libb.o" "$d/liba.so" $LL &&
           "$CXX" $lf -o "$d/main" "$d/main.o" "$d/liba.so" $LL; }; then
        echo "== $v: BUILD FAILED"; rc=1; continue
    fi
    for m in local global; do
        echo "== $v, dlopen $m"
        "$d/main" "$d/libb.so" $m || rc=1
    done
done
echo "output kept in $OUT"
exit $rc
