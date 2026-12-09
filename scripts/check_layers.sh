#!/bin/sh
# Checks that user-space files only include headers from lower layers.
# Usage: check_layers.sh   (run from anywhere; exits 1 on a violation)

set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd -P)
USERSPACE="$ROOT/src/user-space"

# Layer of each directory, from the bottom up. "include" and "shared" are types and may be used by all.
layer_of() {
    case "$1" in
        utils) echo 0 ;;
        core) echo 1 ;;
        lifecycle) echo 2 ;;
        cli/commands) echo 3 ;;
        cli) echo 4 ;;
        .) echo 5 ;;
        *) echo -1 ;;
    esac
}

dir_of_header() {
    found=$(find "$USERSPACE" -name "$1" -not -path "*/include/*" | head -n 1)
    [ -n "$found" ] || return 0
    dirname "${found#"$USERSPACE"/}"
}

status=0
for file in $(find "$USERSPACE" -name '*.c' -o -name '*.h' | grep -v '/include/'); do
    rel=${file#"$USERSPACE"/}
    dir=$(dirname "$rel")
    own=$(layer_of "$dir")

    headers=$(sed -n 's/^#include "\([^"]*\)".*/\1/p' "$file")
    while read -r header; do
        [ -n "$header" ] || continue
        base=$(basename "$header")
        target=$(dir_of_header "$base")
        [ -n "$target" ] || continue
        [ "$target" = "$dir" ] && continue

        if [ "$(layer_of "$target")" -ge "$own" ]; then
            echo "layer violation: $rel includes $header ($target is not below $dir)"
            status=1
        fi
    done <<EOF_HEADERS
$headers
EOF_HEADERS
done

exit "$status"
