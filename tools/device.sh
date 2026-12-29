#!/bin/sh
# Build the FM-1 package, app/build/ambient.fwsc, or with --release 0.1.0 app/build/ambient-0.1.0.fwsc. It only builds: nothing here
# talks to an FM-1.
# Low priority and at most 1.2 GB of memory, so that a runaway build is stopped and not the desktop.
# Needs JieLi's compiler and three files of its SDK (tools/device_setup.sh).
set -e
cd "$(dirname "$0")/../third_party/fm1-base"
LOG=../../app/build/device.log
mkdir -p ../../app/build
unset JIELI_TOOLCHAIN                        # the pinned compiler, so that every build of a version is the same (GitHub's workflow sets its own)
LIMIT="systemd-run --user --scope -q -p MemoryMax=1200M -p MemorySwapMax=200M"
$LIMIT true 2>/dev/null || LIMIT=            # (no user session: a container, or GitHub's build)
$LIMIT nice -n 15 \
    python3 tools/build.py ../../app --sdk "$PWD/.toolchain/ac79-files" "$@" >"$LOG" 2>&1 || { tail -20 "$LOG"; exit 1; }
grep -E '^  (ok|FAIL)|^package' "$LOG"
if grep -q '64-bit multiplies inlined beside loads' "$LOG"; then
    rm -f "../../app/build/ambient${2:+-$2}.fwsc"
    echo "REFUSED: a 64-bit multiply beside loads can crash the FM-1 (bsp/docs/CPU.md). The package was removed."
    exit 1
fi
