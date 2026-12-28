#!/usr/bin/env bash
# Install what backing up, loading and testing an FM-1 needs, on Fedora (x86_64). Safe to run again: it skips what is there.
# It installs on the computer only; nothing here talks to the FM-1.
#
#   tools/install_tools.sh             everything below
#   tools/install_tools.sh --status    only report what is there
#
#   M-Flasher 0.13.0       reads and writes the FM-1's whole flash: backup, restore, install. Unofficial, open source:
#                          https://github.com/tidelands/m-flasher. The download must match the SHA-256 below.
#                          Its package sets up USB access without root, and carries m-bootloader.
#   alsa-utils, git, curl  recording the FM-1's USB audio; fetching the parts below
#   fm1-ambient            conda environment for the hardware tests, where the repository has an environment.yaml
#   fm1-base, compilers    the pinned firmware base, for the simulator tests and builds (tools/setup.sh, device_setup.sh)
#
# sudo is used for dnf and for loading one kernel module.
set -uo pipefail
cd "$(dirname "$(readlink -f "$0")")/.." || exit 1

VERSION=0.13.0
RPM=m-flasher-$VERSION-1.x86_64.rpm
URL=https://github.com/tidelands/m-flasher/releases/download/v$VERSION/$RPM
SHA=377814ad2fc9440a4f93c130bb36b294ed6200d83bcc5c21fa8b0c1bd8628d19
T=third_party/fm1-base/.toolchain

die() { printf '\nSTOPPED: %s\n' "$1" >&2; shift; [ $# = 0 ] || printf '  %s\n' "$@" >&2; exit 1; }
step() { printf '\n== %s\n' "$*"; }
has() { command -v "$1" >/dev/null 2>&1; }

have_flasher() { [ "$(m-flasher --version 2>/dev/null)" = "$VERSION" ]; }
have_packages() { has arecord && has git && has curl && has python3; }
have_sg() { [ -d /sys/module/sg ] || [ -d /sys/class/scsi_generic ]; }
have_env() { [ ! -f environment.yaml ] || { has conda && conda run -n fm1-ambient python -c 'import numpy, mido, rtmidi' >/dev/null 2>&1; }; }
have_base() { [ -f third_party/fm1-base/tools/build.py ] && [ -d $T/zig ] && [ -d $T/fm1-reader ]; }
have_compiler() { [ -d $T/jieli ] && [ -s $T/ac79-files/cpu/wl82/tools/cfg/eq_cfg_hw.bin ]; }

status() {
    local missing=0
    line() { if "$1"; then echo "  ok       $2"; else echo "  MISSING  $2"; missing=1; fi; }
    step "Status"
    line have_flasher "M-Flasher $VERSION"
    line have_sg "the kernel's sg module, which M-Flasher goes through"
    line have_packages "arecord, git, curl, python3"
    [ ! -f environment.yaml ] || line have_env "conda environment fm1-ambient"
    line have_base "fm1-base and the simulator's compiler"
    line have_compiler "the compiler for the FM-1"
    return $missing
}

case ${1:-} in
    --status) status; exit ;;
    "") ;;
    *) sed -n '2,/^set /p' "$0" | sed '$d; s/^# \{0,1\}//'; [[ $1 = -h || $1 = --help ]]; exit ;;
esac

[ "$(id -u)" != 0 ] || die "Run this as yourself, without sudo. It asks for sudo where it needs it."
has dnf || die "This script is for Fedora (dnf)." "M-Flasher has packages for other systems: https://github.com/tidelands/m-flasher/releases"
[ "$(uname -m)" = x86_64 ] || die "This script is for x86_64; this computer is $(uname -m)."

if ! have_packages; then
    step "Fedora packages"
    sudo dnf install alsa-utils git curl python3 || die "dnf did not install the packages."
fi

if ! have_flasher; then
    step "M-Flasher $VERSION"
    D=$(mktemp -d) || die "Cannot make a temporary directory."
    trap 'rm -rf "$D"' EXIT
    curl -fL --proto '=https' --retry 3 --connect-timeout 15 -o "$D/$RPM" "$URL" || die "The download failed: $URL"
    echo "$SHA  $D/$RPM" | sha256sum -c --quiet || die "The download is not the file this script expects, so it was not installed." "$URL"
    echo "The download matches its SHA-256."
    chmod 755 "$D"      # dnf reads it as root, and its helpers as other users
    sudo dnf install "$D/$RPM" || die "dnf did not install M-Flasher."
fi

if ! have_sg; then
    step "Kernel module sg"
    sudo modprobe sg || die "Could not load the sg module."
fi

if ! have_env; then
    step "Conda environment fm1-ambient"
    has conda || die "conda is not installed: sudo dnf install conda, then run this again."
    if conda env list | grep -q '^fm1-ambient '; then conda env update -n fm1-ambient -f environment.yaml
    else conda env create -f environment.yaml; fi || die "conda did not make the environment."
fi

if ! have_base; then
    step "fm1-base and the simulator's compiler"
    tools/setup.sh || die "tools/setup.sh failed."
fi

if ! have_compiler; then
    step "The compiler for the FM-1"
    tools/device_setup.sh || die "tools/device_setup.sh failed."
fi

status || die "Something is still missing, as listed above."
printf '\nDone. Next, with the FM-1 connected and switched on:\n  %s/tools/fm1.sh --backup\n' "$PWD"
