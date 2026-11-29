#!/usr/bin/env python3
"""RACK mockups: shelves of N64 box spines with a detail panel (HTML -> PNG with Chromium).
Made-up game names only (the host tests' stand-ins and more like them)."""
import hashlib, html, os, random, sys

OUT = sys.argv[1]
ROOT = sys.argv[2]  # the psgopher checkout (fonts, logo)
FONTS = ROOT + "/.deps/src"
LOGO = ROOT + "/ps5/art/logo.png"

WORDS_A = ["Aero", "Kart", "Bomb", "Turbo", "Star", "Mystic", "Iron", "Crystal", "Shadow", "Neon", "Polar",
           "Rocket", "Thunder", "Jungle", "Cosmic", "Pixel", "Wild", "Frost", "Blaze", "Lunar", "Hyper",
           "Royal", "Metal", "Ocean", "Desert", "Sky", "Dragon", "Phantom", "Rally", "Gravity", "Echo",
           "Solar", "Vector", "Titan", "Ninja", "Robo", "Wave", "Volt", "Comet", "Atlas"]
WORDS_B = ["Racer", "Champs", "Squad", "Legends", "Quest", "Arena", "League", "Rush", "Tactics", "Pilot",
           "Warriors", "Tennis", "Golf", "Hockey", "Snowboard", "Party", "Saga", "Strike", "Fighters",
           "Adventure", "Island", "Derby", "Rescue", "Raiders", "Kingdom", "Odyssey", "Circuit", "Bowl"]
SUFFIX = ["", "", "", " 64", " 64", " II", " 2000", " Deluxe", ": The Lost Gem", " Pro", " Extreme", " World"]

rng = random.Random(64)
names = set(["Aero Racer", "Kart Champs", "Bomb Squad 64", "1080 Racer", "007 Agent"])
while len(names) < 260:
    names.add(rng.choice(WORDS_A) + " " + rng.choice(WORDS_B) + rng.choice(SUFFIX))
GAMES = sorted(names, key=lambda n: (not n[0].isalpha(), n.lower()))

# spine colours: N64 boxes of the three regions, and a colour of the game's own (taken from its cover)
OWN = ["#c8302c", "#2a59c7", "#1f9e57", "#e2a31b", "#7a3fc4", "#d0582a", "#1aa3b8", "#b32d76", "#4a4a52",
       "#2e7d32", "#0d47a1", "#bf360c", "#5d4037", "#37474f", "#880e4f", "#f9a825"]

def h(name, k=0):
    return int(hashlib.md5((name + str(k)).encode()).hexdigest(), 16)

def gid(name):
    a = "ABCDEFGHJKLMNPQRSTUVWXZ"
    v = h(name)
    return "N" + a[v % 23] + a[(v // 23) % 23] + "EPJ"[(v // 529) % 3]

def spine(name, selected=False, width=None, height=None):
    v = h(name)
    region = gid(name)[-1]
    own = OWN[v % len(OWN)]
    w = width or (24 + v % 3 * 2)
    ht = height or (146 - (v >> 4) % 3 * 5)
    # US: the black band with the game's colour; PAL: grey-white with a coloured stripe; JP: white with its colour
    if region == "E":
        body, ink, band = "#141416", "#eeeeee", own
    elif region == "P":
        body, ink, band = "#dfe1e4", "#16181b", own
    else:
        body, ink, band = "#f4f4f2", "#1b1b1b", own
    sel = " sel" if selected else ""
    title = html.escape(name.upper())
    return (f'<div class="sp{sel}" style="--w:{w}px;--h:{ht}px;--body:{body};--ink:{ink};--band:{band}">'
            f'<div class="sb"></div><div class="st">{title}</div><div class="sl">64</div></div>')

def cover(name, size=300):
    v = h(name)
    c1, c2, c3 = OWN[v % 16], OWN[(v >> 5) % 16], OWN[(v >> 9) % 16]
    rays = "".join(
        f'<polygon points="150,150 {150+260*__import__("math").cos(a/9*6.283):.0f},{150+260*__import__("math").sin(a/9*6.283):.0f} '
        f'{150+260*__import__("math").cos((a+1)/9*6.283):.0f},{150+260*__import__("math").sin((a+1)/9*6.283):.0f}" '
        f'fill="{[c1,c2,c3][a%3]}" opacity="{0.55+0.15*(a%3)}"/>' for a in range(9))
    return (f'<svg viewBox="0 0 300 300" width="{size}" height="{size}"><rect width="300" height="300" fill="#0b1418"/>{rays}'
            f'<rect x="0" y="250" width="300" height="50" fill="#0b1418" opacity=".85"/>'
            f'<text x="16" y="283" fill="#e6f4f2" font-family="JB" font-size="20" font-weight="700">{gid(name)}</text>'
            f'<rect x="250" y="268" width="30" height="12" fill="{c2}"/></svg>')

CSS = f"""
@font-face {{ font-family: BG; src: url(file://{FONTS}/bricolage/fonts/ttf/BricolageGrotesque-ExtraBold.ttf); }}
@font-face {{ font-family: JB; src: url(file://{FONTS}/jetbrains-mono/fonts/ttf/JetBrainsMono-Regular.ttf); }}
@font-face {{ font-family: JB; font-weight: 700; src: url(file://{FONTS}/jetbrains-mono/fonts/ttf/JetBrainsMono-ExtraBold.ttf); }}
* {{ box-sizing: border-box; margin: 0; padding: 0; }}
body {{ width: 1920px; height: 1080px; overflow: hidden; background: radial-gradient(1200px 800px at 20% 30%, #0f2a24 0%, #05100f 55%, #030a0b 100%);
       color: #e6f4f2; font-family: JB; position: relative; }}
.top {{ position: absolute; left: 60px; top: 40px; display: flex; align-items: center; gap: 18px; }}
.top img {{ width: 72px; height: 72px; }}
.top b {{ font-family: BG; font-size: 30px; display: block; }}
.top small {{ font-size: 12px; letter-spacing: 4px; color: #a3c2be; }}
.tabs {{ position: absolute; left: 822px; top: 54px; border: 1px solid rgba(140,230,220,.25); border-radius: 30px; padding: 6px; display: flex; gap: 6px; }}
.tabs span {{ padding: 14px 26px; font-size: 14px; letter-spacing: 3px; border-radius: 24px; color: #a3c2be; }}
.tabs span.on {{ background: #e6f4f2; color: #031014; font-weight: 700; }}
.clock {{ position: absolute; right: 62px; top: 72px; font-size: 14px; letter-spacing: 3px; color: #a3c2be; }}
.hints {{ position: absolute; left: 64px; bottom: 22px; font-size: 11px; letter-spacing: 3px; color: #a3c2be; display: flex; gap: 44px; }}
.hints i {{ font-style: normal; color: #e6f4f2; margin-right: 10px; }}
/* the case */
.case {{ position: absolute; left: 44px; top: 132px; width: 1270px; height: 820px; }}
.head {{ position: absolute; left: 30px; top: 18px; }}
.head b {{ font-family: BG; font-size: 22px; letter-spacing: 1px; color: #f3dcb0; }}
.head small {{ display: block; margin-top: 6px; font-size: 12px; letter-spacing: 2px; color: #a3c2be; }}
.wood {{ position: absolute; left: 18px; right: 18px; top: 84px; bottom: 70px; border-radius: 4px;
        background: linear-gradient(90deg, #3b2a1a 0, #5a4029 14px, #2b1e12 18px, #120d09 26px, #120d09 calc(100% - 26px), #2b1e12 calc(100% - 18px), #5a4029 calc(100% - 14px), #3b2a1a 100%);
        box-shadow: 0 30px 60px rgba(0,0,0,.6), inset 0 0 0 1px rgba(255,220,170,.08); }}
.shelf {{ position: absolute; left: 26px; right: 26px; height: 186px; display: flex; align-items: flex-end; gap: 1px; padding: 0 8px;
         background: linear-gradient(180deg, #0a0806 0%, #17110c 70%, #20170f 100%); overflow: hidden; }}
.shelf::after {{ content: ""; position: absolute; left: 0; right: 0; bottom: 0; height: 12px;
         background: linear-gradient(180deg, #8a6a45 0, #6b4f31 30%, #3d2b19 100%); box-shadow: 0 6px 10px rgba(0,0,0,.7); z-index: 3; }}
.sp {{ position: relative; flex: 0 0 var(--w); width: var(--w); height: var(--h); margin-bottom: 12px; background: var(--body);
      box-shadow: inset 2px 0 0 rgba(255,255,255,.18), inset -2px 0 0 rgba(0,0,0,.35), 1px 0 2px rgba(0,0,0,.6); border-radius: 1px; }}
.sp .sb {{ position: absolute; left: 0; right: 0; top: 0; height: 26px; background: var(--band); }}
.sp .sb::after {{ content: ""; position: absolute; left: 0; right: 0; bottom: -3px; height: 3px; background: rgba(0,0,0,.35); }}
.sp .st {{ position: absolute; left: 50%; top: 32px; bottom: 26px; writing-mode: vertical-rl; transform: translateX(-50%);
          font-family: JB; font-weight: 700; font-size: 9.5px; letter-spacing: .5px; color: var(--ink); white-space: nowrap; overflow: hidden; }}
.sp .sl {{ position: absolute; left: 3px; right: 3px; bottom: 5px; height: 15px; border-radius: 2px; background: var(--band);
          font: 700 9px JB; color: #fff; text-align: center; line-height: 15px; }}
.sp.sel {{ transform: translateY(-12px); z-index: 2; outline: 2px solid #5dff6a; box-shadow: 0 0 24px 4px rgba(93,255,106,.55), 0 20px 20px rgba(0,0,0,.6); }}
.letter {{ position: relative; flex: 0 0 28px; height: 60px; margin-bottom: 12px; align-self: flex-end; background: linear-gradient(180deg,#d9c6a0,#a88d62);
          color: #2b1e12; font: 700 15px BG; text-align: center; padding-top: 6px; border-radius: 3px 3px 0 0; box-shadow: 1px 0 3px rgba(0,0,0,.6); }}
.az {{ position: absolute; left: 30px; bottom: 24px; display: flex; gap: 22px; font-size: 13px; color: #a3c2be; letter-spacing: 1px; }}
.az .on {{ color: #031014; background: #5dff6a; padding: 0 6px; border-radius: 3px; font-weight: 700; }}
.az .off {{ opacity: .35; }}
.chips {{ position: absolute; left: 64px; bottom: 64px; display: flex; gap: 10px; align-items: center; font-size: 11px; letter-spacing: 3px; color: #a3c2be; }}
.chips span {{ border: 1px solid rgba(140,230,220,.3); border-radius: 20px; padding: 10px 14px; letter-spacing: 0; color: #e6f4f2; font-size: 13px; }}
.chips span.on {{ background: #e6f4f2; color: #031014; font-weight: 700; }}
/* the panel */
.panel {{ position: absolute; right: 64px; top: 150px; width: 470px; bottom: 112px; border: 1px solid rgba(140,230,220,.22); border-radius: 16px;
         background: rgba(7,17,21,.86); overflow: hidden; }}
.hero {{ position: relative; height: 330px; overflow: hidden; }}
.hero .shot {{ position: absolute; inset: 0; filter: blur(2px) saturate(1.2) brightness(.55); transform: scale(1.06); }}
.hero .box {{ position: absolute; left: 50%; top: 34px; transform: translateX(-50%); width: 300px; height: 250px; background: #141416;
             box-shadow: 0 18px 40px rgba(0,0,0,.75), -6px 0 0 #0a0a0c; border-radius: 3px; overflow: hidden; }}
.box .band {{ position: absolute; left: 0; right: 0; top: 0; height: 30px; background: #141416; border-bottom: 3px solid var(--band);
             font: 700 13px BG; color: #fff; padding: 6px 12px; letter-spacing: 2px; }}
.box .art {{ position: absolute; left: 0; right: 0; top: 33px; bottom: 0; }}
.box .art svg {{ width: 100%; height: 100%; }}
.box .gid {{ position: absolute; right: 12px; top: 7px; font: 700 12px JB; color: #a3c2be; }}
.hero::after {{ content: ""; position: absolute; left: 0; right: 0; bottom: 0; height: 60px; background: linear-gradient(180deg, transparent, rgba(7,17,21,1)); }}
.pbody {{ padding: 4px 28px 0; }}
.eyebrow {{ font-size: 11px; letter-spacing: 4px; color: #5dff6a; }}
.ptitle {{ font-family: BG; font-size: 38px; line-height: 1.05; margin: 8px 0 6px; }}
.genre {{ font-size: 13px; color: #ffb648; margin-bottom: 12px; }}
.grid {{ display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-bottom: 14px; }}
.grid div {{ background: #0b1a1f; border-radius: 6px; padding: 9px 12px; }}
.grid small {{ display: block; font-size: 9.5px; letter-spacing: 3px; color: #a3c2be; margin-bottom: 4px; }}
.grid b {{ font-size: 15px; font-weight: 400; }}
.desc {{ font-size: 12px; line-height: 1.6; color: #c9dcd9; }}
.play {{ position: absolute; left: 28px; right: 28px; bottom: 24px; display: flex; gap: 10px; }}
.play span {{ border: 1px solid rgba(140,230,220,.3); border-radius: 22px; padding: 12px 16px; font-size: 13px; }}
.play span.go {{ flex: 1; text-align: center; background: #5dff6a; color: #031014; font-weight: 700; border: 0; }}
.note {{ position: absolute; right: 64px; bottom: 74px; width: 470px; font-size: 11px; color: #ffb648; letter-spacing: 1px; text-align: right; }}
"""

def shot(name):
    v = h(name, 7)
    c1, c2 = OWN[v % 16], OWN[(v >> 6) % 16]
    return (f'<svg class="shot" viewBox="0 0 470 330" preserveAspectRatio="none"><defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1">'
            f'<stop offset="0" stop-color="#7fb7e8"/><stop offset=".55" stop-color="#cfe6f5"/><stop offset=".56" stop-color="{c1}"/><stop offset="1" stop-color="#20301a"/></linearGradient></defs>'
            f'<rect width="470" height="330" fill="url(#g)"/><polygon points="0,200 120,120 220,190 330,100 470,180 470,330 0,330" fill="{c2}" opacity=".7"/>'
            f'<rect x="300" y="40" width="140" height="22" fill="#000" opacity=".5"/><text x="310" y="56" fill="#fff" font-size="14" font-family="JB">TIME 1:24.06</text></svg>')

def panel(name, eyebrow="IN THE RACK"):
    v = h(name)
    band = OWN[v % 16]
    region = {"E": "USA", "P": "Europe (PAL)", "J": "Japan"}[gid(name)[-1]]
    genre = ["Racing", "Action, Adventure", "Sports", "Fighting", "Platform", "Puzzle", "Shooter"][v % 7]
    return f"""<div class="panel"><div class="hero">{shot(name)}
<div class="box" style="--band:{band}"><div class="band">{html.escape(name.upper())}</div><div class="gid">{gid(name)}</div><div class="art">{cover(name)}</div></div></div>
<div class="pbody"><div class="eyebrow">{eyebrow}</div><div class="ptitle">{html.escape(name)}</div><div class="genre">{genre} · 1-4 players</div>
<div class="grid"><div><small>GAME ID</small><b>{gid(name)}</b></div><div><small>REGION</small><b>{region}</b></div>
<div><small>SAVE MEMORY</small><b>EEPROM 4K</b></div><div><small>PAK</small><b>Rumble</b></div>
<div><small>PLAYED</small><b>10 h · yesterday</b></div><div><small>N64 MEMORY</small><b>8 MB</b></div></div>
<div class="desc">{html.escape(name)} is a game for the Nintendo 64, stood in for by the mockup: the description of the kind Wikipedia's summaries give, three or four lines of it, cut where it no longer fits the panel…</div></div>
<div class="play"><span class="go">✕ Power on</span><span>□ Probes</span><span>△ Game page</span></div></div>"""

def page(shelves_html, sel, title, sub, az_on="A", az_off="", chips=None, note=""):
    az = "".join(f'<span class="{"on" if c == az_on else ("off" if c in az_off else "")}">{c}</span>' for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ#")
    chips = chips or [("SORT", None), ("A-Z", True), ("Recently played", False), ("Most played", False), ("Size", False),
                      ("R3 REGION", None), ("All regions", True)]
    ch = "".join(f'<span class="{"on" if on else ""}">{t}</span>' if on is not None else f'<em style="font-style:normal;margin-left:14px">{t}</em>' for t, on in chips)
    return f"""<!doctype html><html><head><meta charset="utf-8"><style>{CSS}</style></head><body>
<div class="top"><img src="file://{LOGO}"><div><b>PSGopher</b><small>RACK · {len(GAMES)} CARTRIDGES</small></div></div>
<div class="tabs"><span>HOME</span><span class="on">RACK</span><span>BENCH</span></div><div class="clock">SUN 19:28</div>
<div class="case"><div class="head"><b>{title}</b><small>{sub}</small></div><div class="wood">{shelves_html}</div><div class="az">{az}</div></div>
<div class="chips">{ch}</div>
{panel(sel)}
<div class="note">{note}</div>
<div class="hints"><span><i>← → ↑ ↓</i>CARTRIDGE</span><span><i>L2 · R2</i>LETTER</span><span><i>✕</i>POWER ON</span><span><i>△</i>GAME PAGE</span><span><i>□</i>SORT</span><span><i>○</i>HOME</span></div>
</body></html>"""

def shelves(games, sel, letters=False, per_row=None, gap_top=6):
    """fill the shelves left to right, as many spines as fit a row"""
    rows, row, width, limit = [], [], 0, 1170
    last = None
    for g in games:
        items = []
        if letters and g[0].upper() != last:
            last = g[0].upper()
            items.append(("L", last if last.isalpha() else "#"))
        items.append(("G", g))
        for kind, val in items:
            w = 29 if kind == "L" else 24 + h(val) % 3 * 2 + 1
            if width + w > limit:
                rows.append(row)
                row, width = [], 0
            row.append((kind, val))
            width += w
    rows.append(row)
    out = []
    for i, r in enumerate(rows[:4]):
        cells = "".join(f'<div class="letter">{v}</div>' if k == "L" else spine(v, v == sel) for k, v in r)
        out.append(f'<div class="shelf" style="top:{gap_top + i*170}px;height:170px">{cells}</div>')
    return "".join(out)

os.makedirs(OUT, exist_ok=True)
sel = "Kart Champs"
pages = {
    "rack-1-shelves": page(shelves(GAMES, sel), sel, "THE CARTRIDGE RACK", "Browse your shelves · A to Z",
                           az_on="K", note=""),
    "rack-2-letters": page(shelves(GAMES, sel, letters=True), sel, "THE CARTRIDGE RACK",
                           "Letter cards between the games: L2 · R2 jump from card to card", az_on="K"),
    "rack-3-filtered": page(shelves([g for g in GAMES if gid(g).endswith("P")], [g for g in GAMES if gid(g).endswith("P")][9], letters=True),
                            [g for g in GAMES if gid(g).endswith("P")][9], "EUROPE (PAL) · A TO Z",
                            "A filter leaves the shelves partly filled; the empty wood stays",
                            chips=[("SORT", None), ("A-Z", True), ("Recently played", False), ("Most played", False), ("Size", False),
                                   ("R3 REGION", None), ("Europe (PAL)", True)], az_on="", az_off="QXYZ"),
}
for k, v in pages.items():
    open(f"{OUT}/{k}.html", "w").write(v)
print("\n".join(pages))
