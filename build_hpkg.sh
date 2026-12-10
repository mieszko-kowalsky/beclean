#!/bin/sh
set -e
make
rm -rf pkg_build
mkdir -p pkg_build/apps pkg_build/data/deskbar/menu/Applications
cp objects.*/BeClean pkg_build/apps/BeClean
chmod 755 pkg_build/apps/BeClean
resattr -O -o pkg_build/apps/BeClean objects.*/BeClean.rsrc
mimeset -f pkg_build/apps/BeClean
ln -sf ../../../../apps/BeClean pkg_build/data/deskbar/menu/Applications/BeClean

cat > pkg_build/.PackageInfo << 'PKG'
name			beclean
version			1.4.1-1
architecture	x86_64
summary			"Native system cleaning and diagnostics tool for Haiku"
description		"BeClean is a lightweight, native Haiku utility for safely previewing (Dry-Run) and cleaning temporary files, old package states, system logs and browser caches. Supports instant English and Polish language switching."
packager		"BeClean Project <beclean@haiku-os.org>"
vendor			"BeClean Project"
licenses {
	"MIT"
}
copyrights {
	"2026 BeClean Project"
}
provides {
	beclean = 1.4.1
	app:BeClean = 1.4.1
}
requires {
	haiku
}
PKG

rm -f beclean-1.4.1-1-x86_64.hpkg
package create -C pkg_build beclean-1.4.1-1-x86_64.hpkg
rm -rf pkg_build
echo "Package created: beclean-1.4.1-1-x86_64.hpkg"
