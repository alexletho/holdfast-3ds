#!/bin/bash
# Builds the 3DS app; accepts make targets, e.g. `3ds/tools/build.sh script`.
# devkitPro's make cannot handle spaces in paths, so a repo path with spaces is built from a space-free mirror.
set -u
root="$(cd "$(dirname "$0")/../.." && pwd)"
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export DEVKITARM="${DEVKITARM:-$DEVKITPRO/devkitARM}"

case "$root" in
*" "*)
    tmp="${TMPDIR:-/tmp}"
    mirror="${tmp%/}/holdfast-3ds-build"
    mkdir -p "$mirror"
    rsync -a --delete --exclude build --exclude build-script --exclude '*.3dsx' --exclude '*.smdh' --exclude '*.elf' \
        "$root/3ds" "$root/source" "$root/tests" "$mirror/" || exit 1
    (cd "$mirror/3ds" && make "$@") || exit $?
    # Only after a successful make: copy back what it left (none after `clean`), and report a failed copy.
    shopt -s nullglob
    out=("$mirror/3ds/"*.3dsx "$mirror/3ds/"*.smdh)
    if [ ${#out[@]} -gt 0 ]; then cp -f "${out[@]}" "$root/3ds/" || exit 1; fi
    exit 0
    ;;
*)
    cd "$root/3ds" && make "$@"
    ;;
esac
