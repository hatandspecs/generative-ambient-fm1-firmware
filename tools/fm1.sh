#!/usr/bin/env bash
# Back up, restore and load the firmware of an M-VAVE FM-1, through M-Flasher (tools/install_tools.sh installs it).
#
#   tools/fm1.sh --backup [DIR]        save the whole flash: factory firmware, patches, settings, boot loader
#   tools/fm1.sh --restore [WHICH]     put such a backup back
#   tools/fm1.sh --load [WHICH]        test a firmware package, then install it
#   tools/fm1.sh --check [WHICH]       only test the package; the FM-1 is not needed
#   tools/fm1.sh --list                the backups, and whether each is whole
#
# WHICH is a file or a directory; with several candidates in a directory, a list to choose from.
#   --load, --check   a .fwsc file, or a directory of them. Default: this repository's build, app/build
#   --restore         a backup's directory or .bin file. Default: the backups in ~/fm1-backups
# Options:
#   --keep-bootloader   with --restore: leave the boot loader that is on the FM-1 now
#   --port NAME         the FM-1's MIDI name, when a firmware uses one that is not recognized
# FM1_BACKUPS sets another directory than ~/fm1-backups.
#
# Nothing is written to the FM-1 until M-Flasher has shown its plan and "yes" is typed.
set -uo pipefail

HERE=$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)
BACKUPS=${FM1_BACKUPS:-$HOME/fm1-backups}
BUILD=$HERE/app/build
TESTED=0.13.0
NEED_RESTART=
PORT=

say() { printf '%s\n' "$@"; }
step() { printf '\n== %s\n' "$*"; }
die() { printf '\nSTOPPED: %s\n' "$1" >&2; shift; [ $# = 0 ] || printf '  %s\n' "$@" >&2; exit 1; }
usage() { sed -n '2,/^set /p' "$0" | sed '$d; s/^# \{0,1\}//'; }

# Leave the FM-1 as it was found, unless a write may have been cut off.
finish() {
    local code=$?
    trap - EXIT
    if [ -n "$NEED_RESTART" ]; then
        step "Starting the FM-1 again"
        m-flasher restart || say "It did not start by itself. Switch it off and on."
    fi
    exit $code
}
trap finish EXIT
trap 'exit 130' INT TERM

need_tools() {
    command -v m-flasher >/dev/null || die "M-Flasher is not installed." "Run: $HERE/tools/install_tools.sh"
    local v; v=$(m-flasher --version 2>/dev/null)
    [ "$v" = "$TESTED" ] || say "note: this script was written for M-Flasher $TESTED; this is ${v:-an unknown version}"
}

# Bring the one connected FM-1 into download mode.
connect() {
    step "Connecting to the FM-1"
    local found name
    found=$(m-flasher find 2>&1)
    if grep -q '^/dev/' <<<"$found"; then
        say "It is in download mode already."
        NEED_RESTART=1
        return
    fi
    name=$PORT
    if [ -z "$name" ] && ! grep -q $'^midi\t' <<<"$found"; then
        name=$(sed -n 's/^midi?\t\(.*\) (not recognised.*/\1/p' <<<"$found" | grep -m1 AMBIENT)
        [ -n "$name" ] || die "No FM-1 found." "${found:-M-Flasher sees no MIDI port and no unit in download mode.}" \
            "Check that it is switched on, with a USB data cable straight into the computer." \
            "If its firmware does not start and m-bootloader is installed: switch it off, hold REC, switch it on, run this again." \
            "If its firmware uses another MIDI name: add --port NAME."
    fi
    if [ -n "$name" ]; then m-flasher download-mode --port "$name"; else m-flasher download-mode; fi ||
        die "The FM-1 did not enter download mode." "Switch it off and on and try once more. Nothing was written."
    NEED_RESTART=1
}

# A backup is a directory with two copies, read one after the other, that must be equal. -> their paths, one per line
copies() { find "$1" -maxdepth 1 -name '*.bin' ! -name '*partial*' 2>/dev/null | sort; }
whole() {
    local c; mapfile -t c < <(copies "$1")
    [ ${#c[@]} = 2 ] && python3 -I "$HERE/tools/check_backup.py" "${c[@]}" >/dev/null 2>&1
}
field() { python3 -I -c 'import json,sys; print(json.load(open(sys.argv[1])).get(sys.argv[2], "unknown"))' "${1%.bin}.json" "$2" 2>/dev/null || echo unknown; }
is_factory() { [[ $1 =~ ^(FM-1|MiniFM)[\ _]0[0-9][0-9](\ \(stock\))?$ ]]; }
newest_first() { find "$1" -mindepth 1 -maxdepth 1 -type d ! -name automatic ! -name logs 2>/dev/null | sort -r; }

# choose PROMPT LABEL... -> sets CHOICE to the index
choose() {
    local prompt=$1 i answer; shift
    CHOICE=0
    [ $# = 1 ] && return
    for ((i = 1; i <= $#; i++)); do printf '  %d  %s\n' "$i" "${!i}"; done
    read -rp "$prompt [1-$#, anything else stops]: " answer || answer=
    [[ $answer =~ ^[0-9]{1,3}$ ]] && ((10#$answer >= 1 && 10#$answer <= $#)) || die "Nothing chosen. Nothing was written."
    CHOICE=$((10#$answer - 1))
}

accept() {
    local answer
    say "$1"
    read -rp "Type \"accept\" to go on anyway: " answer || answer=
    [ "$answer" = accept ] || die "Not accepted. Nothing was written."
}

# Run a M-Flasher command that writes, with its own question left in place. Ctrl-C is off, as it would cut a write.
# -> WROTE: yes, same (already there), no (declined), refused, nostart or failed; the output is kept in $BACKUPS/logs
write_flash() {
    local log; log=$BACKUPS/logs/$(date +%Y%m%d-%H%M%S)-$1.log
    mkdir -p "$BACKUPS/logs" "$BACKUPS/automatic" || die "Cannot write in $BACKUPS."
    say "M-Flasher now shows its plan. Only the full word yes writes; any other answer stops."
    say "Once it writes: leave the cable in and the power on. Ctrl-C is switched off."
    NEED_RESTART=
    trap '' INT
    m-flasher "$@" --backup-dir "$BACKUPS/automatic" 2>&1 | tee "$log"
    local code=${PIPESTATUS[0]}
    trap 'exit 130' INT
    LOG=$log
    if grep -q 'Nothing written\.$' "$log"; then WROTE=no NEED_RESTART=1
    elif grep -q '^Nothing to write' "$log"; then WROTE=same
    elif [ "$code" = 0 ]; then WROTE=yes
    elif ! grep -q '^Writing 0x' "$log"; then WROTE=refused NEED_RESTART=1
    elif grep -q '^Done: ' "$log"; then WROTE=nostart
    else WROTE=failed; fi
}

report_failed_write() {
    die "The write did not finish." "Do NOT switch the FM-1 off, and leave the cable in. It is still in download mode." \
        "Run the same command again; what is already right is skipped." "Or put the backup back: $HERE/tools/fm1.sh --restore" \
        "Log: $LOG"
}

do_backup() {
    local root=${1:-$BACKUPS} dir i out f
    need_tools
    mkdir -p "$root" && root=$(cd "$root" && pwd) || die "Cannot create $root."
    [ -w "$root" ] || die "Cannot write in $root."
    if git -C "$root" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        die "$root is inside a git repository." "A backup holds M-VAVE's firmware and this unit's own keys. Choose a directory outside."
    fi
    (($(df -Pk "$root" | awk 'NR==2 {print $4}') > 10240)) || die "Less than 10 MB free in $root."
    connect
    dir=$root/$(date +%Y%m%d-%H%M%S)
    mkdir "$dir" || die "Cannot create $dir."
    for i in 1 2; do
        step "Reading the whole flash, copy $i of 2"
        out=$(m-flasher backup "$dir" 2>&1); local code=$?
        printf '%s\n' "$out"
        if [ $code != 0 ]; then
            mv "$dir" "$dir-NOT-SAFE"
            die "Copy $i failed. The FM-1 was only read, never written." "Try another cable or USB port, then run this again."
        fi
    done
    step "Comparing the two copies"
    local c; mapfile -t c < <(copies "$dir")
    if [ ${#c[@]} != 2 ] || ! python3 -I "$HERE/tools/check_backup.py" "${c[@]}"; then
        mv "$dir" "$dir-NOT-SAFE"
        die "This backup is not safe to rely on; it is kept as $dir-NOT-SAFE." \
            "The FM-1 was only read, never written. Try another cable or USB port, then run this again."
    fi
    f=$(field "${c[0]}" firmware)
    if is_factory "$f"; then say "It holds the factory firmware: $f"
    else say "NOTE: it holds \"$f\", which is not recognized as M-VAVE's factory firmware. It restores that, with its data."; fi
    [ "$(field "${c[0]}" app)" = OK ] || say "NOTE: M-Flasher reports the installed firmware as: $(field "${c[0]}" app)"
    say "" "Saved: $dir" "Copy that directory to a second disk. To put it back: $HERE/tools/fm1.sh --restore $(printf %q "$dir")"
}

# -> BACKUP: the first copy of the newest whole backup, one of the factory firmware if there is one
find_backup() {
    local d first= f
    BACKUP=
    while read -r d; do
        whole "$d" || continue
        f=$(copies "$d" | head -1)
        [ -n "$first" ] || first=$f
        if is_factory "$(field "$f" firmware)"; then BACKUP=$f; return; fi
    done < <(newest_first "$BACKUPS")
    BACKUP=$first
}

# -> PACKAGE
find_package() {
    local at=${1:-$BUILD} list labels=() p
    if [ -d "$at" ]; then
        mapfile -t list < <(find "$at" -maxdepth 2 -type f -iname '*.fwsc' -printf '%T@\t%p\n' | sort -rn | cut -f2-)
        [ ${#list[@]} -gt 0 ] || die "No firmware package (.fwsc) in $at." \
            "$([ "$at" = "$BUILD" ] && echo "Build one with $HERE/tools/device.sh" || echo "Name a .fwsc file, or a directory that holds one.")"
        for p in "${list[@]}"; do labels+=("$(date -r "$p" '+%Y-%m-%d %H:%M')  $(stat -c %s "$p") bytes  $p"); done
        [ ${#list[@]} = 1 ] || say "Firmware packages in $at, newest first:"
        choose "Which one" "${labels[@]}"
        PACKAGE=${list[$CHOICE]}
    elif [ -f "$at" ]; then PACKAGE=$at
    else die "There is no file or directory $at."; fi
    [ -r "$PACKAGE" ] || die "Cannot read $PACKAGE."
}

test_package() {
    step "Compatibility test"
    python3 -I "$HERE/tools/check_firmware.py" "$PACKAGE" ${BACKUP:+--backup "$BACKUP"} ||
        die "The firmware did not pass the compatibility test, so it was not loaded." "Package: $PACKAGE" "The FAIL lines above say why."
    if ! cmp -s "$PACKAGE" "$BUILD/ambient.fwsc"; then
        say "Not this repository's current build, so its own tests do not apply."
        return
    fi
    step "This repository's own build"
    local newer log=$BUILD/device.log
    newer=$(find "$HERE/app" -path "$BUILD" -prune -o -path "$HERE/app/tests" -prune -o -path "$HERE/app/web" -prune -o \
        -type f -newer "$BUILD/ambient.fwsc" -print | head -5)
    [ -z "$newer" ] || die "The package is older than its source, so the tests would judge something else." "$newer" "Build it again: $HERE/tools/device.sh"
    if ! grep -q '^  ok ' "$log" 2>/dev/null || grep '^  FAIL' "$log"; then
        die "The build for the FM-1 has no clean record in $log." "Build it again: $HERE/tools/device.sh"
    fi
    say "  ok    the build passed its processor and memory checks"
    [ -x "$HERE/tools/check.sh" ] || return 0      # (the public repository has no simulator tests)
    say "  ...   the simulator tests, about 2 minutes"
    out=$("$HERE/tools/check.sh" 2>&1)
    if [ $? != 0 ]; then
        printf '%s\n' "$out" | grep -E 'FAIL|rror' | head -20
        die "The firmware's simulator tests failed, so it was not loaded." "All of the output: $HERE/tools/check.sh"
    fi
    say "  ok    the simulator tests pass"
}

do_load() {
    need_tools
    find_package "${1:-}"
    step "Backup to fall back on"
    find_backup
    [ -n "$BACKUP" ] || die "There is no whole backup in $BACKUPS, so nothing is loaded." "Make one first: $HERE/tools/fm1.sh --backup" \
        "Is it somewhere else? Name that directory in front: FM1_BACKUPS=DIR $HERE/tools/fm1.sh --load"
    say "$BACKUP" "holds: $(field "$BACKUP" firmware)"
    test_package
    is_factory "$(field "$BACKUP" firmware)" || accept "No backup in $BACKUPS is recognized as the factory firmware."

    connect
    step "Is this the FM-1 the backup is from?"
    local info k v want
    info=$(m-flasher info 2>&1) || { printf '%s\n' "$info"; die "Could not read the FM-1. Nothing was written."; }
    printf '%s\n' "$info"
    for k in "flash" "chip key" "unit id"; do
        v=$(sed -n "s/^  $k  *//p" <<<"$info" | head -1)
        want=$(field "$BACKUP" "$k")
        [ "$v" = "$want" ] || die "The connected FM-1 is not the one in the backup: its $k is ${v:-unknown}, the backup's is $want." \
            "Back this one up first: $HERE/tools/fm1.sh --backup"
    done
    if grep -q '^  bootloader  *stock' <<<"$info"; then
        accept "$(printf '%s\n' "This FM-1 has the factory boot loader, which has no key for download mode. If the new firmware hangs" \
            "as it starts, only a dongle or a second FM-1 can reach it. M-Flasher's own boot loader closes that gap" \
            "(README.md, step 5): m-flasher bootloader --restart")"
    fi

    step "Installing $PACKAGE"
    write_flash firmware "$PACKAGE" --restart
    case $WROTE in
        same) say "" "Nothing had to be written: this firmware is on the FM-1 already." "Log: $LOG"; return ;;
        no) die "Not installed. Nothing was written." ;;
        refused) die "M-Flasher refused this package or lost the FM-1 before writing. Nothing was written." "Log: $LOG" ;;
        failed) report_failed_write ;;
        nostart) die "The firmware was written and verified, but M-Flasher did not see it start." "Look at the FM-1's screen. If it stays dark:" \
            "switch it off, hold REC, switch it on, then run $HERE/tools/fm1.sh --restore" "Log: $LOG" ;;
    esac
    say "" "Installed and verified. Leave it on for a minute: a start counts as good after 30 seconds." \
        "To go back: $HERE/tools/fm1.sh --restore" "Log: $LOG"
}

do_restore() {
    local at=${1:-$BACKUPS} file= d f dirs=() labels=()
    need_tools
    step "Choosing the backup"
    if [ -f "$at" ]; then file=$at
    elif [ ! -d "$at" ]; then die "There is no backup $at."
    elif [ -n "$(copies "$at")" ]; then
        whole "$at" || { mapfile -t f < <(copies "$at"); python3 -I "$HERE/tools/check_backup.py" "${f[@]}"
            die "The backup in $at is not two whole, equal copies." "To use one copy all the same, name its .bin file."; }
        file=$(copies "$at" | head -1)
    else
        while read -r d; do
            whole "$d" || { say "  skipped, not whole: $d"; continue; }
            f=$(copies "$d" | head -1)
            dirs+=("$f"); labels+=("$(basename "$d")  $(field "$f" firmware)")
        done < <(newest_first "$at")
        [ ${#dirs[@]} -gt 0 ] || die "There is no whole backup in $at."
        choose "Which one" "${labels[@]}"
        file=${dirs[$CHOICE]}
    fi
    # M-Flasher takes a file without its .json unchecked, so that is refused here
    python3 -I - "$file" <<'P' || die "This backup is not restored." "File: $file"
import hashlib, json, os, sys
p = sys.argv[1]
d = open(p, "rb").read()
def no(why):
    sys.exit("  FAIL  " + why)
if len(d) != 1 << 20:
    no(f"a whole backup has {1 << 20} bytes; this file has {len(d)}")
if "partial" in os.path.basename(p):
    no("M-Flasher marked it partial: it holds a cut-off write")
try:
    want = json.load(open(os.path.splitext(p)[0] + ".json"))["sha256"]
except (OSError, ValueError, KeyError) as e:
    no(f"no checksum to test it with: the .json beside it is missing or damaged ({e})")
if hashlib.sha256(d).hexdigest() != want.lower():
    no("the file is not what was saved: its checksum differs from the .json beside it")
print("  ok    whole, and matches its checksum")
P
    say "$file" "holds: $(field "$file" firmware)"
    [ -n "$KEEP" ] || say "The boot loader in the backup is restored too. --keep-bootloader leaves the present one."
    connect
    step "Restoring"
    write_flash restore "$file" --restart ${KEEP:+--keep-bootloader}
    case $WROTE in
        same) say "" "Nothing had to be written: the FM-1 already holds exactly what the backup holds${KEEP:+, its boot loader aside}." "Log: $LOG"; return ;;
        no) die "Not restored. Nothing was written." ;;
        refused) die "M-Flasher refused this backup or lost the FM-1 before writing. Nothing was written." "Log: $LOG" ;;
        failed) report_failed_write ;;
        nostart) die "The backup was written and verified, but M-Flasher did not see the FM-1 start." "Switch it off and on and look at its screen." "Log: $LOG" ;;
    esac
    say "" "Restored and verified: firmware, patches and settings are as they were in the backup." "Log: $LOG"
}

do_list() {
    local d f n=0
    while read -r d; do
        n=$((n + 1))
        f=$(copies "$d" | head -1)
        if whole "$d"; then say "whole     $d  $(field "$f" firmware)"; else say "NOT SAFE  $d"; fi
    done < <(newest_first "$BACKUPS")
    [ $n -gt 0 ] || say "No backups in $BACKUPS."
}

ACTION= WHICH= KEEP=
while [ $# -gt 0 ]; do
    case $1 in
        --backup | --restore | --load | --check | --list)
            [ -z "$ACTION" ] || die "One action at a time: $ACTION or $1."
            ACTION=$1
            if [ $# -gt 1 ] && [[ $2 != --* ]]; then WHICH=$2; [ -n "$WHICH" ] || die "$1 was given an empty name."; shift; fi ;;
        --keep-bootloader) KEEP=1 ;;
        --port) [ $# -gt 1 ] || die "--port needs a name."; PORT=$2; shift ;;
        -h | --help) usage; exit 0 ;;
        *) usage >&2; die "Unknown option $1." ;;
    esac
    shift
done
[ -z "$KEEP" ] || [ "$ACTION" = --restore ] || die "--keep-bootloader goes with --restore."
BACKUP=
case $ACTION in
    --backup) do_backup "$WHICH" ;;
    --restore) do_restore "$WHICH" ;;
    --load) do_load "$WHICH" ;;
    --check) find_package "$WHICH"; find_backup; test_package; say "" "PASSED: $PACKAGE" ;;
    --list) do_list ;;
    *) usage; exit 2 ;;
esac
