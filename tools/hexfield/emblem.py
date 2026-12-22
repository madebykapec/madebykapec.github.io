"""The emblem (mark.svg), the favicon (favicon.svg) and rune strokes for the madebykapec design.

The emblem: a gold hexagon, a laurel wreath and the North Star, a Norse round shield whose rim
carries a name in Elder Futhark (SHIELD_WORD), an ice reticle and a crimson boss.

    python3 emblem.py assets                        write mark.svg, mark-1x.svg and favicon.svg into assets/
    python3 emblem.py rune raidho                   a rune for a card sigil (48x48 icon, glyph 22 tall)
    python3 emblem.py runeline kaun ansuz perthro   a name in runes for .runeline (glyphs 18 tall)
    python3 emblem.py list                          the runes this script can draw

Runes are drawn as strokes, never set in a font. Left out on purpose (DESIGN.md, 5.3):
othala, algiz, tiwaz and sowilo (so it can never be doubled).
"""
import math
import sys

CX, CY = 120.0, 120.0
GOLD_A, GOLD_B, GOLD_C = "#ffe9b0", "#e9b04a", "#b07a22"
ICE = "#46e6ff"
ICE_HI = "#c8fbff"
CRIMSON = "#ff2d55"


def f(x):
    return f"{x:.2f}".rstrip("0").rstrip(".")


# the name on the shield's rim, in runes (KAPEC: C is written as K, kaun)
SHIELD_WORD = ["kaun", "ansuz", "perthro", "ehwaz", "kaun"]

# runes as polylines in a unit box, y up. The first 18 are the same shapes as build_glyphs() in
# hexfield2.c (the background tiles); laguz is drawn only here.
RUNES = {
    "fehu": [[(-0.15, -0.5), (-0.15, 0.5)], [(-0.15, 0.12), (0.25, 0.44)], [(-0.15, -0.12), (0.25, 0.2)]],
    "uruz": [[(-0.22, -0.5), (-0.22, 0.5), (0.24, 0.12), (0.24, -0.5)]],
    "thurisaz": [[(-0.18, -0.5), (-0.18, 0.5)], [(-0.18, 0.26), (0.2, 0.0), (-0.18, -0.26)]],
    "ansuz": [[(-0.18, -0.5), (-0.18, 0.5)], [(-0.18, 0.5), (0.22, 0.22)], [(-0.18, 0.2), (0.22, -0.08)]],
    "raidho": [[(-0.2, -0.5), (-0.2, 0.5)], [(-0.2, 0.5), (0.2, 0.25), (-0.2, 0.0), (0.22, -0.5)]],
    "kaun": [[(0.16, 0.32), (-0.16, 0.0), (0.16, -0.32)]],
    "gebo": [[(-0.3, 0.5), (0.3, -0.5)], [(0.3, 0.5), (-0.3, -0.5)]],
    "wunjo": [[(-0.15, -0.5), (-0.15, 0.5)], [(-0.15, 0.5), (0.2, 0.25), (-0.15, 0.0)]],
    "hagalaz": [[(-0.24, -0.5), (-0.24, 0.5)], [(0.24, -0.5), (0.24, 0.5)], [(-0.24, 0.2), (0.24, -0.2)]],
    "naudiz": [[(0.0, -0.5), (0.0, 0.5)], [(-0.22, 0.16), (0.22, -0.16)]],
    "isa": [[(0.0, -0.5), (0.0, 0.5)]],
    "jera": [[(-0.06, 0.46), (-0.32, 0.2), (-0.06, -0.06)], [(0.06, 0.06), (0.32, -0.2), (0.06, -0.46)]],
    "eihwaz": [[(0.0, -0.5), (0.0, 0.5)], [(0.0, 0.5), (0.22, 0.28)], [(0.0, -0.5), (-0.22, -0.28)]],
    "perthro": [[(-0.2, -0.5), (-0.2, 0.5)], [(-0.2, 0.5), (0.04, 0.22), (0.26, 0.46)], [(-0.2, -0.5), (0.04, -0.22), (0.26, -0.46)]],
    "berkano": [[(-0.2, -0.5), (-0.2, 0.5)], [(-0.2, 0.5), (0.2, 0.25), (-0.2, 0.0), (0.2, -0.25), (-0.2, -0.5)]],
    "ehwaz": [[(-0.25, -0.5), (-0.25, 0.5)], [(0.25, -0.5), (0.25, 0.5)], [(-0.25, 0.5), (0.0, 0.2), (0.25, 0.5)]],
    "mannaz": [[(-0.25, -0.5), (-0.25, 0.5)], [(0.25, -0.5), (0.25, 0.5)], [(-0.25, 0.5), (0.25, 0.06)], [(0.25, 0.5), (-0.25, 0.06)]],
    "dagaz": [[(-0.3, -0.5), (-0.3, 0.5)], [(0.3, -0.5), (0.3, 0.5)], [(-0.3, 0.5), (0.3, -0.5)], [(-0.3, -0.5), (0.3, 0.5)]],
    "laguz": [[(-0.12, -0.5), (-0.12, 0.5)], [(-0.12, 0.5), (0.22, 0.22)]],
}


def rune_path(name, x, y, size, theta_deg):
    """Path for a rune centred at (x, y), glyph 'up' pointing radially outward at angle theta."""
    phi = math.radians(theta_deg + 90)
    c, s = math.cos(phi), math.sin(phi)
    parts = []
    for poly in RUNES[name]:
        pts = []
        for gx, gy in poly:
            sx, sy = gx * size, -gy * size
            pts.append((x + sx * c - sy * s, y + sx * s + sy * c))
        parts.append("M" + " L".join(f"{f(px)} {f(py)}" for px, py in pts))
    return " ".join(parts)


def hexagon(r, cx=CX, cy=CY):
    pts = []
    for k in range(6):
        a = math.radians(-90 + 60 * k)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def leaf(bx, by, ang, length, width):
    tx, ty = bx + length * math.cos(ang), by + length * math.sin(ang)
    mx, my = (bx + tx) / 2, (by + ty) / 2
    nx, ny = -math.sin(ang), math.cos(ang)
    c1 = (mx + nx * width, my + ny * width)
    c2 = (mx - nx * width, my - ny * width)
    return f"M{f(bx)} {f(by)} Q{f(c1[0])} {f(c1[1])} {f(tx)} {f(ty)} Q{f(c2[0])} {f(c2[1])} {f(bx)} {f(by)}Z"


def laurel(side, r=66.0, cy=CY + 2, a0=104.0, a1=228.0, step=12.4, rmax=74.0):
    """One branch. side=-1 left, +1 right (mirror). Angles in screen degrees (90 = bottom).
    Outer leaves are shortened where they would reach past rmax, so the lowest ones stay inside
    the dashed hexagon."""
    def P(a):
        a = a if side < 0 else 180 - a
        t = math.radians(a)
        return CX + r * math.cos(t), cy + r * math.sin(t)

    # stem
    n = 24
    pts = [P(a0 + (a1 - a0) * i / n) for i in range(n + 1)]
    stem = "M" + " L".join(f"{f(x)} {f(y)}" for x, y in pts)
    leaves = []
    a = a0 + 7
    i = 0
    while a < a1 - 4:
        bx, by = P(a)
        nx_, ny_ = P(a + 1.0)
        tang = math.atan2(ny_ - by, nx_ - bx)  # direction towards the branch tip
        out = math.atan2(by - (cy), bx - CX)    # radial outward
        # rotate tangent towards outside / inside
        def toward(target, amount):
            d = (target - tang + math.pi) % (2 * math.pi) - math.pi
            return tang + d * amount
        L = 15.5 - 3.5 * (a - a0) / (a1 - a0)
        ao = toward(out, 0.42)
        Lo = L
        while Lo > 6 and math.hypot(bx + (Lo + 1.5) * math.cos(ao) - CX, by + (Lo + 1.5) * math.sin(ao) - CY) > rmax:
            Lo -= 0.25
        leaves.append(leaf(bx, by, ao, Lo, 4.6 * Lo / L))
        leaves.append(leaf(bx, by, toward(out + math.pi, 0.42), L * 0.92, 4.2))
        a += step
        i += 1
    bx, by = P(a1)
    px, py = P(a1 - 1.0)
    tip = math.atan2(by - py, bx - px)
    leaves.append(leaf(bx, by, tip, 13.0, 4.0))
    return stem, leaves


def star4(x, y, r, r2):
    pts = []
    for k in range(8):
        a = math.radians(-90 + 45 * k)
        rr = r if k % 2 == 0 else r2
        pts.append((x + rr * math.cos(a), y + rr * math.sin(a)))
    return " ".join(f"{f(px)},{f(py)}" for px, py in pts)


def defs(glow_sd=2.4, glow_layers=2):
    blur = '<feMergeNode in="b"/>' * glow_layers
    return f"""  <defs>
    <filter id="glow" x="-30%" y="-30%" width="160%" height="160%">
      <feGaussianBlur stdDeviation="{glow_sd}" result="b"/>
      <feMerge>{blur}<feMergeNode in="SourceGraphic"/></feMerge>
    </filter>
    <linearGradient id="gold" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0" stop-color="{GOLD_A}"/>
      <stop offset="0.45" stop-color="{GOLD_B}"/>
      <stop offset="1" stop-color="{GOLD_C}"/>
    </linearGradient>
  </defs>"""


# Line weights and glow of the emblem. FULL is mark.svg, drawn for 2x and 3x screens. SMALL is
# mark-1x.svg, the same drawing for 1x screens, where the header's 64 px are 64 real pixels: one
# tight glow instead of a doubled one, lines about 50% heavier, so they land on a whole pixel, and
# a fainter dashed hexagon, which would otherwise smear into a second outline. Two lines sit on
# pixel edges at 64 px: the hexagon's upright sides (moved onto pixel centres by a 1.5% larger
# hexagon, which also suits 48 px) and the crosshair arms on the centre line (drawn 1.6 px wide,
# so they fill the two pixels they straddle instead of greying both).
FULL = dict(glow_sd=2.4, glow_layers=2, hex_r=100, hex_w=3, node_r=3.6, dash_w=1.2, dash_op=0.4,
            stem_w=1.8, leaf_w=1.5, leaf_fill=0.16, ribbon_w=2, rim_w=4, ring_w=1.4,
            rune_w=2.2, rune_r=35.4, dot_r=1.3, tick_w=3, boss_w=2.6, core_r=3)
SMALL = dict(FULL, glow_sd=1.6, glow_layers=1, hex_r=101.5, hex_w=4.6, node_r=4.4, dash_w=1.4, dash_op=0.2,
             stem_w=2.6, leaf_w=2.2, leaf_fill=0.3, ribbon_w=2.8, rim_w=5, ring_w=2,
             rune_w=2.9, rune_r=35.2, dot_r=1.7, tick_w=6, boss_w=3.2, core_r=3.6)


def mark(w=FULL):
    out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 240 240" role="img" aria-labelledby="t">',
           '  <title id="t">madebykapec</title>', defs(w["glow_sd"], w["glow_layers"])]
    out.append('  <g fill="none" stroke-linecap="round" stroke-linejoin="round" filter="url(#glow)">')
    hx = hexagon(w["hex_r"])
    out.append(f'    <polygon points="{" ".join(f"{f(x)},{f(y)}" for x, y in hx)}" stroke="url(#gold)" stroke-width="{f(w["hex_w"])}"/>')
    # the dashed hexagon: each side is 90 long, nine dash periods, so a dash is centred on every corner
    out.append(f'    <polygon points="{" ".join(f"{f(x)},{f(y)}" for x, y in hexagon(90))}" stroke="{ICE}" stroke-opacity="{f(w["dash_op"])}" stroke-width="{f(w["dash_w"])}" stroke-dasharray="4.5 5.5" stroke-dashoffset="2.25"/>')
    # laurel
    for side in (-1, 1):
        stem, leaves = laurel(side)
        out.append(f'    <path d="{stem}" stroke="url(#gold)" stroke-width="{f(w["stem_w"])}"/>')
        out.append(f'    <path d="{" ".join(leaves)}" fill="{GOLD_B}" fill-opacity="{f(w["leaf_fill"])}" stroke="url(#gold)" stroke-width="{f(w["leaf_w"])}"/>')
    # ribbon where the branches meet
    by = CY + 2 + 66
    out.append(f'    <path d="M{f(CX-7)} {f(by-4)} Q{f(CX)} {f(by+2)} {f(CX+7)} {f(by-4)} M{f(CX-2)} {f(by)} Q{f(CX-6)} {f(by+8)} {f(CX-11)} {f(by+13)} M{f(CX+2)} {f(by)} Q{f(CX+6)} {f(by+8)} {f(CX+11)} {f(by+13)}" stroke="{CRIMSON}" stroke-width="{f(w["ribbon_w"])}"/>')
    out.append(f'    <circle cx="{f(CX)}" cy="{f(by-1)}" r="2.4" fill="{CRIMSON}" stroke="none"/>')
    # north star
    out.append(f'    <polygon points="{star4(CX, 46, 9.5, 2.6)}" fill="url(#gold)" stroke="none"/>')
    # shield
    out.append(f'    <circle cx="{f(CX)}" cy="{f(CY)}" r="44" stroke="{ICE}" stroke-width="{f(w["rim_w"])}"/>')
    out.append(f'    <circle cx="{f(CX)}" cy="{f(CY)}" r="27" stroke="{ICE}" stroke-opacity="0.75" stroke-width="{f(w["ring_w"])}"/>')
    names = SHIELD_WORD
    rpaths = []
    for i, nme in enumerate(names):
        th = 270 + 72 * i
        t = math.radians(th)
        rpaths.append(rune_path(nme, CX + w["rune_r"] * math.cos(t), CY + w["rune_r"] * math.sin(t), 13, th))
    out.append(f'    <path d="{" ".join(rpaths)}" stroke="{ICE_HI}" stroke-width="{f(w["rune_w"])}"/>')
    dots = []
    for i in range(5):
        t = math.radians(306 + 72 * i)
        dots.append(f'<circle cx="{f(CX + w["rune_r"] * math.cos(t))}" cy="{f(CY + w["rune_r"] * math.sin(t))}" r="{f(w["dot_r"])}"/>')
    out.append(f'    <g fill="{ICE}" stroke="none">{"".join(dots)}</g>')
    # reticle
    out.append(f'    <path d="M{f(CX)} {f(CY-22.5)} V{f(CY-13)} M{f(CX)} {f(CY+13)} V{f(CY+22.5)} M{f(CX-22.5)} {f(CY)} H{f(CX-13)} M{f(CX+13)} {f(CY)} H{f(CX+22.5)}" stroke="{ICE}" stroke-width="{f(w["tick_w"])}"/>')
    out.append(f'    <circle cx="{f(CX)}" cy="{f(CY)}" r="8" stroke="{CRIMSON}" stroke-width="{f(w["boss_w"])}"/>')
    out.append(f'    <circle cx="{f(CX)}" cy="{f(CY)}" r="{f(w["core_r"])}" fill="{GOLD_A}" stroke="none"/>')
    # hexagon vertex nodes
    out.append('    <g fill="url(#gold)" stroke="none">' + "".join(f'<circle cx="{f(x)}" cy="{f(y)}" r="{f(w["node_r"])}"/>' for x, y in hx) + "</g>")
    out.append("  </g>")
    out.append("</svg>")
    return "\n".join(out) + "\n"


def favicon():
    out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 240 240">', defs(3.2)]
    out.append('  <g fill="none" stroke-linecap="round" stroke-linejoin="round" filter="url(#glow)">')
    out.append(f'    <polygon points="{" ".join(f"{f(x)},{f(y)}" for x, y in hexagon(104))}" fill="#070b10" stroke="url(#gold)" stroke-width="12"/>')
    out.append(f'    <circle cx="{f(CX)}" cy="{f(CY)}" r="54" stroke="{ICE}" stroke-width="14"/>')
    out.append(f'    <path d="M{f(CX)} {f(CY-36)} V{f(CY-20)} M{f(CX)} {f(CY+20)} V{f(CY+36)} M{f(CX-36)} {f(CY)} H{f(CX-20)} M{f(CX+20)} {f(CY)} H{f(CX+36)}" stroke="{ICE}" stroke-width="10"/>')
    out.append(f'    <circle cx="{f(CX)}" cy="{f(CY)}" r="9" fill="{CRIMSON}" stroke="none"/>')
    out.append("  </g>")
    out.append("</svg>")
    return "\n".join(out) + "\n"


def sigil_glyph(name):
    """The rune for a card sigil: centred in the 48x48 icon, 22 tall, upright."""
    return f'<path class="sigil__glyph" d="{rune_path(name, 24, 24, 22, 270)}"/>'


def runeline(names):
    """A name in runes for .runeline__runes: glyphs 18 tall every 26 units, ice dots between them."""
    w = 26 * (len(names) - 1) + 24
    path = " ".join(rune_path(n, 12 + 26 * i, 12, 18, 270) for i, n in enumerate(names))
    dots = "".join(f'<circle cx="{25 + 26 * i}" cy="12" r="1.4"/>' for i in range(len(names) - 1))
    return (f'<svg class="runeline__runes" viewBox="0 0 {w} 24"><g fill="none" stroke="{ICE_HI}" stroke-width="2" '
            f'stroke-linecap="round" stroke-linejoin="round"><path d="{path}"/></g><g fill="{ICE}">{dots}</g></svg>')


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else ""
    if cmd in ("rune", "runeline"):
        names = sys.argv[2:]
        unknown = [n for n in names if n not in RUNES]
        if not names or unknown:
            sys.exit(f"unknown or missing rune: {' '.join(unknown) or '(none)'}; known: {' '.join(RUNES)}")
        print(sigil_glyph(names[0]) if cmd == "rune" else runeline(names))
    elif cmd == "list":
        print(" ".join(RUNES))
    elif cmd:
        open(f"{cmd}/mark.svg", "w").write(mark())
        open(f"{cmd}/mark-1x.svg", "w").write(mark(SMALL))
        open(f"{cmd}/favicon.svg", "w").write(favicon())
    else:
        sys.exit(__doc__)
