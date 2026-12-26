#!/opt/freeware/bin/bash
# Runs configure for the headless version in $LO_ROOT/obj-headless.
# usage: JOBS=32 configure-headless.sh [more configure options]
. "$(dirname "$0")/env.sh"
cd "$LO_ROOT/obj-headless" || exit 1
exec nice -n 20 ./configure \
  --srcdir="$LO_ROOT/core" --enable-option-checking=yes \
  --disable-gui --without-java --disable-python --disable-odk \
  --disable-dbus --disable-cups --disable-gstreamer-1-0 \
  --disable-database-connectivity --disable-postgresql-sdbc --disable-firebird-sdbc --disable-mariadb-sdbc \
  --disable-ldap --disable-gio --disable-dconf --disable-skia --disable-pdfium --disable-coinmp --disable-lpsolve \
  --disable-sdremote --disable-online-update --disable-extension-update --disable-librelogo \
  --disable-scripting-beanshell --disable-scripting-javascript --disable-ccache --disable-crashdump \
  --without-system-zlib --without-system-freetype --without-system-fontconfig \
  --disable-nss --disable-openssl --disable-curl --disable-libcmis --without-webdav --with-tls=no \
  --without-fonts --without-doxygen --without-help --without-myspell-dicts --without-galleries --without-junit \
  --with-lang=en-US --with-parallelism=${JOBS:-8} --with-external-tar=$LO_ROOT/dl "$@"
