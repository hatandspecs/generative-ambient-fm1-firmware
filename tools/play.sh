#!/bin/sh
# Build the browser version and serve it on this machine only. Ctrl-C stops it. Usage: tools/play.sh [--no-build]
set -e
cd "$(dirname "$0")/.."
[ "$1" = --no-build ] || { nice -n 15 python3 third_party/fm1-base/tools/build.py app --web >/dev/null 2>&1; python3 tools/web_page.py; }
echo "open http://127.0.0.1:8096/"
exec python3 -m http.server 8096 --bind 127.0.0.1 --directory app/build/emu
