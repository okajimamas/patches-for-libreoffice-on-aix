#!/opt/freeware/bin/bash
# Collects in $LO_ROOT/gtk3rt what localc needs besides instdir: libraries, fonts, icons, settings.
# usage: make-gtk3rt.sh ICONS FONTS [PIXMAN]
#   ICONS: a directory with the PNG icon themes Adwaita and hicolor
#   FONTS: a directory with more fonts, for example Noto Sans CJK
#   PIXMAN: a libpixman-1.a to use in place of the one in /opt/freeware (see README.md)
H=$(cd "$(dirname "$0")" && pwd); . "$H/env.sh"; umask 022; set -e
[ $# -ge 2 ] || { echo "usage: $0 ICONS FONTS [PIXMAN]" >&2; exit 2; }
R=$LO_ROOT/gtk3rt; F=$DEPS_DIR
mkdir -p $R/lib $R/etc/gtk-3.0 $R/share/glib-2.0 $R/share/X11 $R/share/fonts
python3 $H/gtk3rt-libs.py | awk '$1 ~ /^\// {print $1}' > $R/libs.txt
while read f; do
    b=$(basename $f); case $f in /opt/freeware/lib/*) [ -e /opt/freeware/lib64/$b ] && f=/opt/freeware/lib64/$b;; esac
    cp -L $f $R/lib/$b
done < $R/libs.txt
# GLib names these two with their full path. Another copy of libintl would not know the translations.
for b in libintl.a libiconv.a; do rm -f $R/lib/$b; ln -s /opt/freeware/lib/$b $R/lib/$b; done
cp -r $F/share/glib-2.0/schemas $R/share/glib-2.0/; cp -r $F/share/themes $R/share/; cp -r $F/share/X11/locale $R/share/X11/
cp -r /opt/freeware/share/mime $R/share/; cp -r "$1" $R/share/icons
cp -r "$2" $R/share/fonts/; cp -rL /opt/freeware/share/fonts/dejavu $R/share/fonts/
: > $R/etc/loaders.cache
printf '[Settings]\ngtk-icon-theme-name=Adwaita\ngtk-theme-name=Adwaita\ngtk-font-name=Sans 10\n' > $R/etc/gtk-3.0/settings.ini
sed "s|@LO_ROOT@|$LO_ROOT|g" $H/gtk3rt-fonts.conf.in > $R/etc/fonts.conf
[ -z "$3" ] || { rm -f $R/lib/libpixman-1.a; cp -L "$3" $R/lib/libpixman-1.a; }
chmod -R a+rX $R
