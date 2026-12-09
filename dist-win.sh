#!/bin/sh
# Called by make dist.win. Run from the source directory.
set -eu
make_cmd=$1
win_cc=$2
zip_cmd=$3
release_number=${4:-}
case "$release_number" in
    '') archive=rogue-c2-windows.zip ;;
    [0-9][0-9][0-9]) archive="rogue-c2-windows-$release_number.zip" ;;
    *) echo 'RELEASE_NUMBER must contain exactly three digits.' >&2; exit 1 ;;
esac
# Allow a compiler command such as "ccache gcc", as in Makefile CC.
target=$($win_cc -dumpmachine) || exit 1
case "$target" in
    x86_64-*mingw*) ;;
    *) echo 'dist.win requires an x86_64 MinGW-w64 compiler (MSYS2 UCRT64 recommended).' >&2; exit 1 ;;
esac
command -v "$zip_cmd" >/dev/null 2>&1 || { echo 'dist.win requires Info-ZIP zip.' >&2; exit 1; }
mkdir -p dist
# Temporary directory is on the same filesystem as the destination ZIP.
work=$(mktemp -d dist/.win-build.XXXXXXXX)
trap 'rm -rf -- "$work"' 0
trap 'exit 1' HUP INT TERM
build="$work/build"
folder='Rogue Clone II Japanese Edition'
package="$work/$folder"
mkdir -p "$build" "$package"
cp ./*.c ./*.h Makefile rogue-c2.rc rogue-c2.ico "$build/"
# Release variants are intentionally independent of config.mk, caller make
# overrides and exported flags. Only the selected compiler is inherited.
for variant in ja en original; do
    case "$variant" in
        ja) name=rogue-c2; lang=-DJAPAN; orig=; color=-DCOLOR; topsco=-DTOPSCO ;;
        en) name=rogue-c2-en; lang=; orig=; color=-DCOLOR; topsco=-DTOPSCO ;;
        original) name=rogue-c2-original; lang=; orig=-DORIGINAL; color=; topsco= ;;
    esac
    MAKEFLAGS= MFLAGS= MAKEOVERRIDES= "$make_cmd" -C "$build" all \
        CC="$win_cc" PROGRAM="$name" PROG= FILEDIR= \
        SAVEFILE="$name.save" SCOREFILE="$name.scores" \
        ESAVEFILE="$name.esave" SCREENFILE="$name.screen" \
        CFLAGS= BASE_CFLAGS= CPPFLAGS= LDFLAGS= LDLIBS= \
        LANG_CFLAGS="$lang" ORIGINAL_CFLAGS="$orig" \
        COLOR_CFLAGS="$color" TOPSCO_CFLAGS="$topsco"
    cp "$build/$name.exe" "$package/$name.exe"
done
# Render the single-source Markdown documentation as plain UTF-8 text.
for lang in ja en; do
    awk -f readme-to-text.awk "README_Windows_$lang.md" > "$package/README_Windows_$lang.txt"
done
cp LICENSE.txt ROGUE.txt "$package/"
cp -R original-docs "$package/"
# A fresh ZIP each time: no stale entries and no ZIP inside the ZIP.
(cd "$work" && "$zip_cmd" -q -r release.zip "$folder")
mv -f "$work/release.zip" "dist/$archive"
printf '%s\n' "Created dist/$archive"
