#!/bin/sh
# Fetch what a build for the FM-1 needs into third_party/fm1-base/.toolchain (gitignored): JieLi's compiler, 25 MB, checked
# by fm1-base's own script, and the three SDK files every package carries. fm1-base's script clones the SDK for those,
# which times out on gitee; here they come one by one from the commit it pins, checked against the hashes in its build.py.
set -e
cd "$(dirname "$0")/../third_party/fm1-base"
tools/setup_toolchain.sh --only jieli
D=.toolchain/ac79-files/cpu/wl82/tools
U=https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/raw/d179b4484759423312073f5fbb232501aa491047/cpu/wl82/tools
mkdir -p $D/cfg
for f in uboot.boot cfg_tool.bin cfg/eq_cfg_hw.bin; do
    [ -s $D/$f ] || curl -sSfL --proto '=https' --connect-timeout 10 --max-time 60 --retry 4 -o $D/$f $U/$f
done
cd $D && sha256sum -c - <<'H'
4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4  uboot.boot
276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b  cfg_tool.bin
41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d  cfg/eq_cfg_hw.bin
H
