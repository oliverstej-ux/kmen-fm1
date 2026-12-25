"""fm1.toml ir_pass: which functions are made small and which fast. ir_cold.py SRC.ll DST.ll [unit]
What is drawn rarely or decided once a picture (the files in COLD) is translated as small as it goes (minsize); the few loops
that fill the canvas (HOT) for speed; the sound and the platform stay as the build has them. The compiler is too old for
the pragma that would say this in the source."""
import re, sys
from pathlib import Path
APP = Path(__file__).resolve().parent.parent
COLD = "app.c alive.h anatomy.h beings.h cast.h dance.h dancer.h evolve.h eye.h groove.h hand.h loops.h melody.h myth.h pages.h shaman.h tale.h tale2.h viz.h".split()
HOT = set("an_field an_flesh an_rings an_line an_bone an_draw al poly hline disc fill_ kv_begin kv_rect kv_text kv_line page_blit dimmed word_glow an_dance an_other an_between an_copy an_back an_sort shape DS DL dbar dthorn dhair dspring dfig dat rift_blit sinking t_replay al_clip t_paths t_poly pol tpt_ t_whirl t_lock bu_hair tline TW".split())
names = set()
for f in COLD:
    names |= set(re.findall(r"^(?:static|void|int)\b[^;{}=]*?\b(\w+)\([^;]*$", (APP / f).read_text(), re.M))
src, dst = Path(sys.argv[1]), Path(sys.argv[2])
s = src.read_text()
groups = dict(re.findall(r"^attributes #(\d+) = \{ (.*) \}$", s, re.M))
new, n = {}, [0, 0]
top = max(map(int, groups)) + 1
def define(m):
    global top
    name = m[2]
    kind = "hot" if name in HOT else "cold" if name in names else None
    g = m[4]
    if not kind or "alwaysinline" in groups[g] or "PLAT_RAM" in m[0] or 'section "' in m[0]:
        return m[0]
    if (g, kind) not in new:
        a = " ".join(w for w in re.findall(r'"[^"]*"="[^"]*"|"[^"]*"|\S+', groups[g]) if w not in ("optsize", "minsize"))
        new[g, kind] = (top, a if kind == "hot" else "minsize optsize " + a)
        top += 1
    n[kind == "cold"] += 1
    return m[1] + name + m[3] + "#" + str(new[g, kind][0]) + m[5]
s = re.sub(r'^(define [^\n]*?@"?)([\w.$]+)("?\([^\n]*?)#(\d+)([^\n]*\{)$', define, s, flags=re.M)
s += "".join(f"\nattributes #{i} = {{ {a} }}" for i, a in new.values()) + "\n"
dst.write_text(s)
print(f"ir_cold: {n[1]} functions small, {n[0]} fast")
