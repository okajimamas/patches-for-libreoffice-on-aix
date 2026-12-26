#!/opt/freeware/bin/bash
# Runs configure for the GTK3 version with NSS in $LO_ROOT/obj.
# usage: JOBS=32 configure-gtk3.sh [more configure options]
. "$(dirname "$0")/env.sh"
cd "$LO_ROOT/obj" || exit 1
exec nice -n 20 ./configure \
  --srcdir="$LO_ROOT/core" --enable-option-checking=yes \
  --enable-gtk3 --disable-gtk4 --disable-qt5 --disable-qt6 --disable-kf5 --disable-kf6 --x-includes=$DEPS_DIR/include --x-libraries=$DEPS_DIR/lib --without-java --disable-python --disable-odk \
  --disable-dbus --disable-cups --disable-gstreamer-1-0 \
  --disable-postgresql-sdbc --disable-firebird-sdbc --disable-mariadb-sdbc \
  --disable-ldap --disable-gio --disable-dconf --disable-skia --disable-pdfium --disable-coinmp --disable-lpsolve \
  --disable-sdremote --disable-online-update --disable-extension-update --disable-librelogo \
  --disable-scripting-beanshell --disable-scripting-javascript --disable-ccache --disable-crashdump \
  --without-system-zlib --with-system-freetype --with-system-fontconfig --with-system-cairo --with-system-epoxy --disable-opengl \
  --disable-curl --disable-libcmis --without-webdav --with-tls=openssl --with-system-openssl \
  --without-doxygen --without-help --without-myspell-dicts --without-galleries --without-junit \
  --with-lang=en-US --with-parallelism=${JOBS:-8} --with-external-tar=$LO_ROOT/dl "$@"
