#!/bin/sh
# Fetch the pinned fm1-base and the compiler for the browser version (checksums checked by fm1-base's own script).
set -e
cd "$(dirname "$0")/.."
mkdir -p third_party && cd third_party
[ -d fm1-base ] || git clone https://github.com/tidelands/fm1-base
cd fm1-base
git checkout -q ef33f45cd9ed0b999e897378cb549922cf6f0176
git submodule update --init --recursive
tools/setup_toolchain.sh --only zig,fm1-reader
