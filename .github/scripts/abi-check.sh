#!/bin/sh
set -eu

base_rev=$1
work=$2

mkdir "$work"

build() {
    if ! meson setup "$work/$1-build" "$2" --prefix=/usr --libdir=lib --buildtype=debug \
        -Dintrospection=disabled -Ddocumentation=false -Dman-pages=false -Dscreenshots=false \
        -Dbuild-demos=false -Dbuild-testsuite=false -Dbuild-examples=false -Dbuild-tests=false \
        >"$work/$1-setup.log" 2>&1; then
        tail -n 30 "$work/$1-setup.log"
        return 1
    fi
    meson compile -C "$work/$1-build"
    meson install -C "$work/$1-build" --destdir "$work/$1-stage" >/dev/null
}

soname() {
    readelf -d "$1" | sed -n 's/.*(SONAME).*\[\(.*\)\]/\1/p'
}

git worktree add --detach "$work/base" "$base_rev" >/dev/null
build base "$work/base"
build head "$PWD"

library=libsit-1.so
if [ ! -e "$work/base-stage/usr/lib/$library" ]; then
    echo "$library: the base revision does not ship it, nothing to compare"
    git worktree remove --force "$work/base"
    exit 0
fi
old=$(readlink -f "$work/base-stage/usr/lib/$library")
new=$(readlink -f "$work/head-stage/usr/lib/$library")
status=0
if [ "$(soname "$old")" != "$(soname "$new")" ]; then
    echo "$library: soname changed from $(soname "$old") to $(soname "$new"), incompatible changes are allowed"
else
    rc=0
    abidiff --no-added-syms --hd1 "$work/base-stage/usr/include/sit-1" --hd2 "$work/head-stage/usr/include/sit-1" "$old" "$new" || rc=$?
    if [ $((rc & 3)) -ne 0 ]; then
        echo "$library: abidiff could not compare the libraries"
        status=1
    elif [ $((rc & 12)) -ne 0 ]; then
        echo "$library: the ABI changed without a soversion bump; only additions are allowed"
        status=1
    else
        echo "$library: ABI compatible"
    fi
fi

git worktree remove --force "$work/base"
exit $status
