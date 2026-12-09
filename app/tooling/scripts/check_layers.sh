#!/bin/sh
# Checks that every C file only includes headers from lower layers of its own service, or from app/shared.
# Usage: check_layers.sh   (run from anywhere; exits 1 on a violation or on a folder with no declared layer)

set -eu

APP=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd -P)

# The layers of each folder, from the bottom up, as "<unit> <rank>".
# A folder that is not listed here fails, so a new folder must get a place in the order first.
layer_of() {
    case "$1" in
        shared/include) echo "shared 0" ;;
        services/loader/resources/src/include) echo "loader 0" ;;
        services/loader/resources/src/utils) echo "loader 1" ;;
        services/loader/resources/src/core) echo "loader 2" ;;
        services/loader/resources/src/lifecycle) echo "loader 3" ;;
        services/loader/resources/src/cli/commands) echo "loader 4" ;;
        services/loader/resources/src/cli) echo "loader 5" ;;
        services/loader/resources/src) echo "loader 6" ;;
        services/bpf-modules/resources/src/include) echo "bpf-modules 0" ;;
        services/bpf-modules/resources/src/bpf) echo "bpf-modules 1" ;;
        services/bpf-modules/resources/src/bpf/modules) echo "bpf-modules 2" ;;
        *) echo "unknown" ;;
    esac
}

dir_of_header() {
    found=$(find "$APP/services" "$APP/shared" -path '*/tests' -prune -o -name "$1" -print | head -n 1)
    [ -n "$found" ] || return 0
    dirname "${found#"$APP"/}"
}

status=0
files=$(find "$APP/services" "$APP/shared" -path '*/tests' -prune -o \( -name '*.c' -o -name '*.h' \) ! -name vmlinux.h -print)

for file in $files; do
    dir=$(dirname "${file#"$APP"/}")
    own=$(layer_of "$dir")
    if [ "$own" = unknown ]; then
        echo "no layer declared for folder: $dir (add it to layer_of in $0)"
        status=1
        continue
    fi
    own_unit=${own% *}
    own_rank=${own#* }

    headers=$(sed -n 's/^#include "\([^"]*\)".*/\1/p' "$file")
    while read -r header; do
        [ -n "$header" ] || continue
        target=$(dir_of_header "$(basename "$header")")
        [ -n "$target" ] || continue
        [ "$target" = "$dir" ] && continue

        layer=$(layer_of "$target")
        unit=${layer% *}
        rank=${layer#* }
        [ "$unit" = shared ] && continue

        if [ "$unit" != "$own_unit" ]; then
            echo "layer violation: ${file#"$APP"/} includes $header from another service ($target)"
            status=1
        elif [ "$rank" -ge "$own_rank" ]; then
            echo "layer violation: ${file#"$APP"/} includes $header ($target is not below $dir)"
            status=1
        fi
    done <<EOF_HEADERS
$headers
EOF_HEADERS
done

exit "$status"
