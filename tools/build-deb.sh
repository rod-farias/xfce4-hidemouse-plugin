#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Build the plugin and create a .deb package in dist/.
# Usage: tools/build-deb.sh
#
# The package maintainer is taken from DEBFULLNAME and DEBEMAIL, falling back
# to the git user.name and user.email settings.
set -e

cd "$(dirname "$0")/.."
root=$(pwd)

pkg=xfce4-hidemouse-plugin
version=$(meson introspect meson.build --projectinfo 2>/dev/null \
          | python3 -c 'import json,sys; print(json.load(sys.stdin)["version"])')
arch=$(dpkg --print-architecture)
name="${DEBFULLNAME:-$(git config user.name || true)}"
email="${DEBEMAIL:-$(git config user.email || true)}"
if [ -z "$name" ] || [ -z "$email" ]; then
  echo "Set DEBFULLNAME and DEBEMAIL to identify the package maintainer" >&2
  exit 1
fi
maintainer="$name <$email>"

builddir="$root/build-deb"
stage="$root/build-deb/stage"
rm -rf "$builddir"

meson setup "$builddir" --prefix=/usr --buildtype=release >/dev/null
ninja -C "$builddir"
DESTDIR="$stage" meson install -C "$builddir" --no-rebuild >/dev/null

# The hicolor-icon-theme trigger regenerates the icon cache on installation;
# it must not be shipped in the package (it conflicts with that package's file).
find "$stage" -name icon-theme.cache -delete
strip --strip-unneeded "$stage"/usr/lib/*/xfce4/panel/plugins/libhidemouse.so

# Library dependencies computed from the binary.
mkdir -p "$builddir/shlibs/debian"
printf 'Source: %s\n\nPackage: %s\nArchitecture: any\n' "$pkg" "$pkg" \
  > "$builddir/shlibs/debian/control"
shlibs=$(cd "$builddir/shlibs" && dpkg-shlibdeps -O \
           "$stage"/usr/lib/*/xfce4/panel/plugins/libhidemouse.so 2>/dev/null \
         | sed -n 's/^shlibs:Depends=//p')

docdir="$stage/usr/share/doc/$pkg"
install -d -m 755 "$stage/usr/share/doc" "$docdir" "$stage/DEBIAN"
chmod 755 "$stage/usr/share/doc"
install -m 644 README.md "$docdir/"
cat > "$docdir/changelog" <<EOF
$pkg ($version) unstable; urgency=low

  * Version $version.

 -- $maintainer  $(date -R)
EOF
gzip -9n "$docdir/changelog"
cat > "$docdir/copyright" <<EOF
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: $pkg

Files: *
Copyright: 2026 Rodrigo Farías
License: GPL-2.0-or-later
 On Debian systems, the full text of the GNU General Public License
 version 2 can be found in /usr/share/common-licenses/GPL-2.
EOF

chmod 644 "$docdir"/*
installed_size=$(du -sk --exclude=DEBIAN "$stage" | cut -f1)

cat > "$stage/DEBIAN/control" <<EOF
Package: $pkg
Version: $version
Architecture: $arch
Maintainer: $maintainer
Installed-Size: $installed_size
Depends: $shlibs, xfce4-panel
Section: xfce
Priority: optional
Description: Xfce panel plugin to hide and show the mouse cursor
 Adds a button to the Xfce panel that hides or shows the mouse cursor
 with a click, a touchscreen tap or a keyboard shortcut (hidemouse-toggle).
 Requires an X11 session (uses the XFixes extension).
EOF

mkdir -p "$root/dist"
out="$root/dist/${pkg}_${version}_${arch}.deb"
fakeroot dpkg-deb --build --root-owner-group "$stage" "$out" >/dev/null
echo "$out"
