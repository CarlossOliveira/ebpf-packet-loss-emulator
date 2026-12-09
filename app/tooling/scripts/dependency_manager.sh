#!/bin/sh

set -eu

VERBOSE=${VERBOSE:-0}
[ "$VERBOSE" = "1" ] && set -x

[ "$(uname -s)" = "Linux" ] || {
    echo "[!] This project requires Linux."
    exit 1
}

SCRIPT_DIR=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd -P)
PROJECT_ROOT=$(cd -- "$SCRIPT_DIR/../../.." && pwd -P)
DOCS_DIR="$PROJECT_ROOT/deployment/github-pages"

INCLUDE_DIR="$PROJECT_ROOT/app/services/bpf-modules/resources/src/include"
VMLINUX_H="$INCLUDE_DIR/vmlinux.h"

TMP_DIR="${TMPDIR:-/tmp}"
LIBBPF_DIR="$TMP_DIR/libbpf"
LINUX_DIR="$TMP_DIR/linux-bpftool"

DOC_VENV="$PROJECT_ROOT/app/.docs-venv"

# Source builds use fixed tags so a moving branch cannot change what runs as root.
LIBBPF_REF=${LIBBPF_REF:-v1.6.0}
BPFTOOL_REF=${BPFTOOL_REF:-v6.12}

# Lists what this script installed from source, so uninstall removes only that.
SOURCE_INSTALLS="$PROJECT_ROOT/app/.source-installs"

SUDO=${SUDO:-sudo}

apt_install() {
    echo "[*] apt-get install: $*"
    $SUDO apt-get update
    $SUDO apt-get install -y "$@"
}

record_source_install() {
    mkdir -p "$(dirname "$SOURCE_INSTALLS")"
    echo "$1" >> "$SOURCE_INSTALLS"
}

was_installed_from_source() {
    [ -f "$SOURCE_INSTALLS" ] && grep -qx "$1" "$SOURCE_INSTALLS"
}

install_deps() {
    echo "[*] Installing build dependencies..."

    if command -v apt-get >/dev/null 2>&1; then
        echo "[*] Detected apt-based system"

        apt_install \
            git clang llvm gcc make pkg-config \
            libelf-dev zlib1g-dev libreadline-dev iproute2 clang-format \
            python3 python3-venv python3-pip

    elif command -v dnf >/dev/null 2>&1; then
        echo "[*] Detected Fedora (dnf-based system)"

        $SUDO dnf install -y \
            git clang llvm gcc make pkgconf-pkg-config \
            elfutils-libelf-devel zlib-devel readline-devel iproute \
            clang-tools-extra bpftool \
            python3 python3-pip python3-virtualenv

    elif command -v yum >/dev/null 2>&1; then
        echo "[*] Detected yum-based system"

        $SUDO yum install -y \
            git clang llvm gcc make pkgconf-pkg-config \
            elfutils-libelf-devel zlib-devel readline-devel iproute \
            clang-tools-extra bpftool \
            python3-pip python3-virtualenv

    elif command -v apk >/dev/null 2>&1; then
        echo "[*] Detected Alpine system"

        $SUDO apk add \
            git clang llvm gcc make pkgconf \
            elfutils-dev zlib-dev readline-dev iproute2 musl-dev clang-format \
            python3 py3-pip py3-virtualenv

    else
        echo "[!] Unsupported distribution."
        exit 1
    fi
}

install_libbpf_from_packages() {
    if command -v apt-get >/dev/null 2>&1; then
        apt_install libbpf-dev
        return 0
    elif command -v dnf >/dev/null 2>&1; then
        $SUDO dnf install -y libbpf-devel
        return 0
    elif command -v yum >/dev/null 2>&1; then
        $SUDO yum install -y libbpf-devel
        return 0
    elif command -v apk >/dev/null 2>&1; then
        $SUDO apk add libbpf-dev
        return 0
    fi

    return 1
}

install_libbpf() {
    echo "[*] Installing libbpf..."

    PKG_CONFIG_PATH="/usr/local/lib/pkgconfig:/usr/local/lib64/pkgconfig:${PKG_CONFIG_PATH:-}"

    if PKG_CONFIG_PATH="$PKG_CONFIG_PATH" pkg-config --exists libbpf 2>/dev/null; then
        echo "[*] libbpf already available"
        return
    fi

    if install_libbpf_from_packages; then
        echo "[+] libbpf installed via package manager"
        return
    fi

    echo "[*] Building libbpf from source..."

    rm -rf "$LIBBPF_DIR"
    git clone --depth=1 --branch "$LIBBPF_REF" https://github.com/libbpf/libbpf.git "$LIBBPF_DIR"

    make -C "$LIBBPF_DIR/src"
    $SUDO make -C "$LIBBPF_DIR/src" install
    record_source_install libbpf

    if command -v ldconfig >/dev/null 2>&1; then
        $SUDO ldconfig
    fi
}

bpftool_works() {
    [ -x "$1" ] || return 1
    [ -r /sys/kernel/btf/vmlinux ] || return 1

    "$1" version >/dev/null 2>&1 || return 1
    "$1" btf dump file /sys/kernel/btf/vmlinux format c >/dev/null 2>&1 || return 1
}

find_bpftool() {
    for tool in \
        /usr/local/sbin/bpftool \
        /usr/local/bin/bpftool \
        /usr/sbin/bpftool \
        /usr/bin/bpftool
    do
        [ -x "$tool" ] || continue
        bpftool_works "$tool" && { echo "$tool"; return 0; }
    done

    return 1
}

install_bpftool() {
    echo "[*] Installing bpftool..."

    if find_bpftool >/dev/null 2>&1; then
        echo "[*] bpftool already working"
        return
    fi

    if command -v dnf >/dev/null 2>&1; then
        $SUDO dnf install -y bpftool
        return
    fi

    echo "[*] Falling back to kernel build..."

    rm -rf "$LINUX_DIR"
    git clone --depth=1 --branch "$BPFTOOL_REF" https://github.com/torvalds/linux.git "$LINUX_DIR"

    make -C "$LINUX_DIR/tools/bpf/bpftool"
    $SUDO make -C "$LINUX_DIR/tools/bpf/bpftool" install
    record_source_install bpftool
}

generate_vmlinux_h() {
    echo "[*] Generating vmlinux.h..."

    mkdir -p "$INCLUDE_DIR"

    [ -r /sys/kernel/btf/vmlinux ] || {
        echo "[!] BTF not available"
        exit 1
    }

    BPFTool=$(find_bpftool || true)

    [ -n "$BPFTool" ] || {
        echo "[!] bpftool not found"
        exit 1
    }

    "$BPFTool" btf dump file /sys/kernel/btf/vmlinux format c > "$VMLINUX_H"

    echo "[+] Generated $VMLINUX_H"
}

install_documentation_dependencies() {
    echo "[*] Installing documentation dependencies..."

    if command -v apt-get >/dev/null 2>&1; then
        apt_install python3-pip python3-venv doxygen graphviz
    elif command -v dnf >/dev/null 2>&1; then
        $SUDO dnf install -y python3-pip python3-virtualenv doxygen graphviz
    elif command -v yum >/dev/null 2>&1; then
        $SUDO yum install -y python3-pip python3-virtualenv doxygen graphviz
    elif command -v apk >/dev/null 2>&1; then
        $SUDO apk add python3 py3-pip py3-virtualenv doxygen graphviz
    else
        echo "[!] Unsupported distribution."
        exit 1
    fi

    if [ ! -d "$DOC_VENV" ]; then
        python3 -m venv "$DOC_VENV"
    fi

    VENV_PY="$DOC_VENV/bin/python"

    "$VENV_PY" -m pip install --upgrade pip

    if [ ! -f "$DOC_VENV/.deps_installed" ]; then
        "$VENV_PY" -m pip install -r "$DOCS_DIR/requirements.txt"
        touch "$DOC_VENV/.deps_installed"
    fi
}

build_docs() {
    echo "[*] Building docs..."

    mkdir -p "$DOCS_DIR/source/api"

    # The Doxyfile paths are relative to the repository root.
    (cd "$PROJECT_ROOT" && doxygen "$DOCS_DIR/Doxyfile")

    MKDOCS="$DOC_VENV/bin/mkdocs"

    "$MKDOCS" build -f "$DOCS_DIR/config/mkdocs.yml" -d "$PROJECT_ROOT/app/build/docs"

    echo "[+] Docs built"
}

uninstall() {
    echo "[*] Uninstalling project artifacts..."

    rm -f "$VMLINUX_H"
    rm -rf "$LIBBPF_DIR" "$LINUX_DIR"
    rm -rf "$DOC_VENV"

    remove_system_file() {
        if [ -e "$1" ]; then
            echo "[*] Removing $1"
            $SUDO rm -rf "$1"
        fi
    }

    if was_installed_from_source bpftool; then
        remove_system_file /usr/local/bin/bpftool
        remove_system_file /usr/local/sbin/bpftool
    fi

    if was_installed_from_source libbpf; then
        for f in /usr/local/lib/libbpf.* /usr/local/lib64/libbpf.* \
            /usr/local/lib/pkgconfig/libbpf.pc /usr/local/include/bpf; do
            remove_system_file "$f"
        done
    fi

    rm -f "$SOURCE_INSTALLS"

    if command -v ldconfig >/dev/null 2>&1; then
        $SUDO ldconfig
    fi

    echo "[+] Uninstall complete"
}

case "${1:-}" in
    install)
        install_deps
        install_libbpf
        install_bpftool
        generate_vmlinux_h
        echo "[+] Installation complete"
        ;;

    docs)
        install_documentation_dependencies
        build_docs
        ;;

    uninstall)
        uninstall
        ;;

    *)
        echo "Usage: $0 {install|docs|uninstall}"
        exit 1
        ;;
esac