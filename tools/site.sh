#!/bin/sh
# Make the website, app/build/site/: a front page, and the firmware in the browser (emu/) with the fonts it loads (fonts/).
# GitHub Pages serves it (.github/workflows/pages.yml). To see it here: python3 -m http.server 8097 --bind 127.0.0.1 -d app/build/site
set -e
cd "$(dirname "$0")/.."
B=third_party/fm1-base O=app/build/site R=https://github.com/hatandspecs/generative-ambient-fm1-firmware
mkdir -p app/build
nice -n 15 python3 $B/tools/build.py app --web >app/build/web.log 2>&1 || { tail -20 app/build/web.log; exit 1; }
python3 tools/web_page.py
rm -rf $O && mkdir -p $O/licenses
cp -r app/build/emu $B/web/fonts $O/
rmdir $O/emu/* 2>/dev/null || true
cp docs/manual/screens.png $O/
cp LICENSE $O/licenses/GPL-3.0.txt && cp $B/LICENSE $O/licenses/MPL-2.0.txt && cp $B/NOTICE $O/licenses/fm1-base-NOTICE.txt
touch $O/.nojekyll
cat >$O/index.html <<H
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>AMBIENT: generative ambient firmware for the M-VAVE FM-1</title>
<link rel="stylesheet" href="fonts/fonts.css">
<style>
body { margin: 0 auto; max-width: 46rem; padding: 2rem 1rem; background: #0c1013; color: #e6ecef; font: 1.1rem/1.5 Barlow, Helvetica, Arial, sans-serif; }
h1 { line-height: 1.2; } a { color: #5ac8dc; } img { width: 100%; height: auto; }
.play { display: inline-block; padding: .6rem 1.2rem; border-radius: .4rem; background: #5ac8dc; color: #0c1013; font-weight: 600; text-decoration: none; }
small { color: #9fb0b8; }
</style>
</head>
<body>
<h1>AMBIENT: generative ambient firmware for the M-VAVE FM-1</h1>
<p>Slow, generative ambient sound that plays by itself and is steered by hand while it plays.</p>
<p><a class="play" href="emu/">Play it in the browser</a></p>
<ol>
<li>Turn the computer's volume down, then click <b>Switch on</b>.</li>
<li>Click <b>Play</b>. The sound builds up over several seconds.</li>
<li>Turn <b>Patch</b> for another patch. Hold <b>Home</b> while turning it to load the patch's whole scene.</li>
</ol>
<p><img src="screens.png" alt="Six screens: Space, Mood, Tone, Generator, and both pages of Filter"></p>
<ul>
<li><a href="$R/blob/main/docs/manual.md">User manual</a></li>
<li><a href="$R/releases/latest">Download</a> and <a href="$R#readme">how to load it</a></li>
<li><a href="https://hatandspecs.github.io/hamradio/articles/fm1-ambient-firmware-2026-12/">Article with sound samples</a></li>
</ul>
<p><small>Unofficial, and not affiliated with M-VAVE. Copyright (C) 2026 Donald Natale, <a href="licenses/GPL-3.0.txt">GPL-3.0-only</a>,
<a href="$R">source</a>. Built on <a href="https://github.com/tidelands/fm1-base">fm1-base</a> and felucca-bsp
(<a href="licenses/MPL-2.0.txt">MPL-2.0</a>, <a href="licenses/fm1-base-NOTICE.txt">notices</a>). Fonts: <a href="fonts/OFL.txt">OFL</a>.</small></p>
</body>
</html>
H
echo "site: $O, $(du -sh $O | cut -f1)"
