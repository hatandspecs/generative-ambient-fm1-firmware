#!/usr/bin/env python3
"""Finish the browser version: this firmware's names on the panel, in place of the ones printed on the FM-1, and one repair.

    tools/build.py app --web, then: python3 tools/web_page.py      (tools/play.sh and tools/site.sh do both)

It changes the built page in app/build/emu/ and not fm1-base, which it comes from. The names are those of
docs/manual/panel.svg. A screen reader gets them too.

The repair: a page has no environment variables, and fm1-base's worklet.js does not say so. The program then reads a wrong count and
stops at the first note, when the second core's stand-in looks for one (getenv in host/plat_host.c)."""
from pathlib import Path

PAGE = Path(__file__).resolve().parent.parent / "app/build/emu/index.html"
AFTER = "const knobs = panel.knobs, buttons = panel.buttonsByLabel, keys = panel.keys;\n"
VOLUME = '"aria-label": "MASTER"'
NAMES = """// this firmware's names for the controls (tools/web_page.py)
for (const [c, name] of [
  [knobs.MASTER, "Volume"], [knobs.SELECT, "Resonance"], [knobs.PRESETS, "Patch"], [knobs.ALGORITHM, "Cutoff"],
  [knobs.KNOB1, "Knob 1"], [knobs.KNOB2, "Knob 2"], [knobs.KNOB3, "Knob 3"], [knobs.KNOB4, "Knob 4"],
  [buttons.FX, "Space"], [buttons.SEL, "Mood"], [buttons.ENV, "Tone"], [buttons.LFO, "Generator"], [buttons.EDIT, "Filter"],
  [buttons.GLO, "Show Scale"], [buttons.HOME, "Home"], [buttons.SAVE, "Output"], [buttons.ARP, ""], [buttons.SEQ, ""],
  [buttons.PLAY, "Play"], [buttons.REC, "Tempo"], [buttons["OCT-"], "Keys Down"], [buttons["OCT+"], "Keys Up"]]) {
  const old = [...c.g.querySelectorAll("text")], t = old[0], y = +t.getAttribute("y");
  old.slice(1).forEach((x) => x.remove());
  c.name = name || "Not used";
  t.textContent = name;
  if (c === buttons.PLAY) t.setAttribute("y", y + 6), t.setAttribute("font-size", 15);
  if (c === buttons.LFO) t.setAttribute("font-size", 12), t.setAttribute("letter-spacing", "0");
  if (c === buttons.GLO) {                    // two lines
    const u = t.cloneNode();
    t.textContent = "Show"; u.textContent = "Scale";
    t.setAttribute("y", y - 5); u.setAttribute("y", y + 10);
    t.after(u);
  }
}
"""

page = PAGE.read_text()
if page.count(AFTER) != 1 or page.count(VOLUME) != 1:
    raise SystemExit("web_page: fm1-base's page has changed, or has the names already")
PAGE.write_text(page.replace(AFTER, AFTER + NAMES).replace(VOLUME, '"aria-label": "Volume"')
                .replace('"aria-description": "Volume", ', ""))

WORKLET = PAGE.with_name("worklet.js")
AT = "        proc_exit: () => {},\n"
work = WORKLET.read_text()
if work.count(AT) != 1 or "environ_sizes_get" in work:
    raise SystemExit("web_page: fm1-base's worklet.js has changed: see whether it still needs this")
WORKLET.write_text(work.replace(AT, AT + """        environ_sizes_get: (n, bytes) => {            // none (tools/web_page.py)
          const d = new DataView(this.mem.buffer);
          d.setUint32(n, 0, true); d.setUint32(bytes, 0, true);
          return 0;
        },
"""))
