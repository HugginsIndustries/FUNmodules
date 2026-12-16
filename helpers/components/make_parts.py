#!/usr/bin/env python3
"""Writes the plugin's own knob, its still background, the jack and the screw, in every colour, into res/components/ as
<part>-<colour>.svg. README.md beside it gives the method.

Black and white have palettes tuned by eye. Each other colour's palette is worked out from its base colour by rules
fitted to the approved orange: each of orange's shades keeps its offset from orange in lightness and hue and its share
of orange's chroma, in Oklab, so orange comes out as approved, which the script checks, and a new colour is one line in
COLOURS.
Usage: python3 helpers/components/make_parts.py
"""
import math, os

# Each one's width and height as its Rack counterpart's file gives them, which the plugin's SVGs repeat, so nanovg sizes
# them alike to the last float bit
RACK_SIZES = {
    "knob": ("17.85552px", "17.85938px"),    # Trimpot
    "jack": ("23.7px", "23.7px"),            # PJ301M
    "screw": ("15px", "15px"),               # ScrewBlack
}
def mm(px): return px * 25.4 / 75.0
def to_mm(length): return float(length[:-2]) if length.endswith("mm") else mm(float(length[:-2]))
SIZES = {k: (to_mm(w), to_mm(h)) for k, (w, h) in RACK_SIZES.items()}

def f(x): return f"{x:.4f}".rstrip("0").rstrip(".") if abs(x) > 1e-9 else "0"
def op(name, a): return "" if a >= 1.0 else f' {name}="{f(a)}"'

class Svg:
    def __init__(self, kind):
        self.lw, self.lh = RACK_SIZES[kind]
        self.w, self.h = SIZES[kind]
        self.cx, self.cy = self.w / 2, self.h / 2
        self.defs, self.body, self.n = [], [], 0

    def gid(self):
        self.n += 1
        return f"g{self.n}"

    # A two-stop linear gradient from (x1, y1) to (x2, y2), offsets from the centre in mm, colour c with opacity a
    def linear(self, y1, y2, c1, a1, c2, a2, x1=0.0, x2=0.0):
        i = self.gid()
        self.defs.append(f'<linearGradient id="{i}" gradientUnits="userSpaceOnUse" x1="{f(self.cx + x1)}" y1="{f(self.cy + y1)}" '
                         f'x2="{f(self.cx + x2)}" y2="{f(self.cy + y2)}"><stop offset="0" stop-color="{c1}"{op("stop-opacity", a1)}/>'
                         f'<stop offset="1" stop-color="{c2}"{op("stop-opacity", a2)}/></linearGradient>')
        return f"url(#{i})"

    # A two-stop radial gradient round (x, y), from offset o1 of radius r in c1 to o2 in c2
    def radial(self, x, y, r, c1, a1, c2, a2, o1=0.0, o2=1.0):
        i = self.gid()
        self.defs.append(f'<radialGradient id="{i}" gradientUnits="userSpaceOnUse" cx="{f(self.cx + x)}" cy="{f(self.cy + y)}" r="{f(r)}">'
                         f'<stop offset="{f(o1)}" stop-color="{c1}"{op("stop-opacity", a1)}/>'
                         f'<stop offset="{f(o2)}" stop-color="{c2}"{op("stop-opacity", a2)}/></radialGradient>')
        return f"url(#{i})"

    def circle(self, r, fill, x=0.0, y=0.0, a=1.0):
        self.body.append(f'<circle cx="{f(self.cx + x)}" cy="{f(self.cy + y)}" r="{f(r)}" fill="{fill}"{op("fill-opacity", a)}/>')

    # A ring from radius r1 out to r2, one path of two circles, the inner one a hole
    def ring(self, r1, r2, fill, a=1.0):
        def loop(r):
            x, y = self.cx, self.cy
            return (f"M{f(x - r)} {f(y)}A{f(r)} {f(r)} 0 1 0 {f(x + r)} {f(y)}A{f(r)} {f(r)} 0 1 0 {f(x - r)} {f(y)}Z")
        self.body.append(f'<path d="{loop(r2)}{loop(r1)}" fill-rule="evenodd" fill="{fill}"{op("fill-opacity", a)}/>')

    def polygon(self, points, fill, dx=0.0, dy=0.0, a=1.0):
        pts = " ".join(f"{f(self.cx + x + dx)},{f(self.cy + y + dy)}" for x, y in points)
        self.body.append(f'<polygon points="{pts}" fill="{fill}"{op("fill-opacity", a)}/>')

    def line(self, x1, y1, x2, y2, color, width, a=1.0, cap="round"):
        # fill="none": nanosvg gives a line a black fill, which Rack's svgDraw fills, drawing nanovg's fringe along it
        self.body.append(f'<line x1="{f(self.cx + x1)}" y1="{f(self.cy + y1)}" x2="{f(self.cx + x2)}" y2="{f(self.cy + y2)}" '
                         f'fill="none" stroke="{color}"{op("stroke-opacity", a)} stroke-width="{f(width)}" stroke-linecap="{cap}"/>')

    def text(self):
        out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.lw}" height="{self.lh}" viewBox="0 0 {self.w:.6f} {self.h:.6f}">']
        if self.defs: out.append("<defs>" + "".join(self.defs) + "</defs>")
        out += self.body
        out.append("</svg>")
        return "\n".join(out) + "\n"

BLACK, WHITE = "#000000", "#FFFFFF"

# Each palette's shades: the knob's plastic, the jack's anodised nut and its bushing, and the screw's head, each a lit
# top and a shaded bottom, the flat face's own pair, the pointer, and the knurl's ribs (dark grooves on light parts,
# light ridges on black ones), then the dark edge's opacity, the light rim's at its top and its bottom, and the
# highlight's. The colour of each pair below is its shades', the rest are numbers.
SHADES = ("chamfer", "face", "nut", "nutFace", "bush", "head", "headTop")
TUNED = {
    "black": dict(
        chamfer=("#666666", "#0A0A0A"), face=("#1E1E1E", "#2E2E2E"), pointer="#F2F2F2", rib=(WHITE, 0.10),
        edge=0.6, rim=(0.60, 0.16), spec=0.26,
        nut=("#707070", "#0C0C0C"), nutFace=("#3A3A3A", "#161616"), bush=("#9A9A9A", "#2A2A2A"),
        head=("#8C8C8C", "#121212"), headTop=("#424242", "#222222")),
    "white": dict(
        chamfer=("#FFFFFF", "#A6A6A6"), face=("#E4E4E4", "#F6F6F6"), pointer="#161616", rib=(BLACK, 0.20),
        edge=0.45, rim=(0.70, 0.15), spec=0.5,
        nut=("#FFFFFF", "#ABABAB"), nutFace=("#F4F4F4", "#D2D2D2"), bush=("#E2E2E2", "#8E8E8E"),
        head=("#FFFFFF", "#A0A0A0"), headTop=("#F2F2F2", "#D6D6D6")),
}
# The approved orange, from its base colour, which every other colour's palette is worked out from
ORANGE_BASE = "#EF7F22"
ORANGE = dict(
    chamfer=("#FFB774", "#A44F0C"), face=("#E5741A", "#F48C36"), pointer="#161616", rib=(BLACK, 0.22),
    edge=0.55, rim=(0.60, 0.12), spec=0.35,
    nut=("#FFBE80", "#A24C0A"), nutFace=("#F59240", "#D96A14"), bush=("#E08A44", "#7A3A08"),
    head=("#FFBA78", "#9E4A0A"), headTop=("#F69546", "#DE7018"))
# The colours worked out from orange, by base colour: the seven panel colours, so each part comes in each panel's colour
COLOURS = {
    "red": "#F1453F", "orange": ORANGE_BASE, "yellow": "#F5C40D", "green": "#3FBE4D",
    "blue": "#33A7F3", "indigo": "#7676F8", "violet": "#BE6DF2",
}

# sRGB to Oklab and back, in Björn Ottosson's matrices, https://bottosson.github.io/posts/oklab/, and sRGB's transfer
# function, https://www.w3.org/TR/css-color-4/#color-conversion-code
def to_linear(c): return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
def from_linear(c): return 12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055

def oklch(hex_colour):
    r, g, b = (to_linear(int(hex_colour[i:i + 2], 16) / 255) for i in (1, 3, 5))
    l = (0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b) ** (1 / 3)
    m = (0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b) ** (1 / 3)
    s = (0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b) ** (1 / 3)
    L = 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s
    A = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s
    B = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s
    return L, math.hypot(A, B), math.atan2(B, A)

def linear_rgb(L, C, h):
    A, B = C * math.cos(h), C * math.sin(h)
    l = (L + 0.3963377774 * A + 0.2158037573 * B) ** 3
    m = (L - 0.1055613458 * A - 0.0638541728 * B) ** 3
    s = (L - 0.0894841775 * A - 1.2914855480 * B) ** 3
    return (4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
            -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
            -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s)

# The colour of lightness L, chroma C and hue h, its chroma cut to the most sRGB holds at that lightness and hue, as CSS
# maps a colour into its gamut (https://www.w3.org/TR/css-color-4/#gamut-mapping, without its clip tolerance)
def from_oklch(L, C, h):
    L = min(max(L, 0.0), 1.0)
    def inside(c): return all(-1e-6 <= v <= 1 + 1e-6 for v in linear_rgb(L, c, h))
    if not inside(C):
        lo, hi = 0.0, C
        for _ in range(40):
            mid = (lo + hi) / 2
            lo, hi = (mid, hi) if inside(mid) else (lo, mid)
        C = lo
    rgb = (round(255 * from_linear(min(max(v, 0.0), 1.0))) for v in linear_rgb(L, C, h))
    return "#" + "".join(f"{v:02X}" for v in rgb)

# A colour's palette from its base colour: each of orange's shades with its offset from orange in lightness and hue and
# its share of orange's chroma kept, and orange's pointer, ribs, edge, rim and highlight
def coloured(base):
    L0, C0, h0 = oklch(ORANGE_BASE)
    L1, C1, h1 = oklch(base)
    def shade(hex_colour):
        L, C, h = oklch(hex_colour)
        return from_oklch(L1 + L - L0, C1 * C / C0, h1 + h - h0)
    p = dict(ORANGE)
    for name in SHADES: p[name] = tuple(shade(c) for c in ORANGE[name])
    return p

PALETTES = dict(TUNED)
for name, base in COLOURS.items(): PALETTES[name] = coloured(base)
if PALETTES["orange"] != ORANGE:
    raise SystemExit("make_parts.py: orange's palette doesn't come out as approved: " + str(PALETTES["orange"]))

# The outline every part shares: a dark edge `w` wide at radius r, black at the palette's opacity, and inside it a light
# rim along the top, white fading toward the bottom
def edges(s, p, r, w=0.15, rim=0.18):
    s.ring(r - w - rim, r - w, s.linear(-r, r, WHITE, p["rim"][0], WHITE, p["rim"][1]))
    s.ring(r - w, r, BLACK, p["edge"])

# The knob's still part: a chamfered rim, lit at the top and shaded at the bottom, round a flat face with a faint
# reverse gradient, its edges, and a soft highlight on the face's top left
def knob_bg(p):
    s = Svg("knob")
    R = min(s.w, s.h) / 2
    s.circle(R, s.linear(-R, R, p["chamfer"][0], 1.0, p["chamfer"][1], 1.0))
    face = 2.2
    s.circle(face, s.linear(-face, face, p["face"][0], 1.0, p["face"][1], 1.0))
    # The face's edge: shaded where the chamfer falls away at the top, lit at the bottom
    s.ring(face - 0.1, face + 0.06, s.linear(-face, face, BLACK, 0.30, WHITE, 0.25))
    s.circle(1.3, s.radial(-0.55, -0.85, 1.3, WHITE, p["spec"], WHITE, 0.0), x=-0.55, y=-0.85)
    edges(s, p, R)
    return s

# The knob's turning part: the knurl's ribs round the chamfer, even all round so they turn without moving the light,
# and the pointer, a line from near the centre to just inside the face's edge, at the top, so it stays on the cap
def knob(p):
    s = Svg("knob")
    R = min(s.w, s.h) / 2
    ribs, (rc, ra) = 24, p["rib"]
    for i in range(ribs):
        t = 2 * math.pi * (i + 0.5) / ribs
        s.line(math.sin(t) * (R - 0.62), -math.cos(t) * (R - 0.62), math.sin(t) * (R - 0.22), -math.cos(t) * (R - 0.22), rc, 0.16, ra, "butt")
    s.line(0, -0.3, 0, -1.75, p["pointer"], 0.46)
    return s

# The jack: a knurled nut in the colour, its flat face, the bushing's end a shade darker in the gap round it, and the
# hole, its lower inner wall lit
def jack(p):
    s = Svg("jack")
    R = s.w / 2
    s.circle(R, s.linear(-R, R, p["nut"][0], 1.0, p["nut"][1], 1.0))
    ribs, (rc, ra) = 40, p["rib"]
    for i in range(ribs):
        t = 2 * math.pi * (i + 0.5) / ribs
        s.line(math.sin(t) * (R - 0.6), -math.cos(t) * (R - 0.6), math.sin(t) * (R - 0.2), -math.cos(t) * (R - 0.2), rc, 0.14, ra, "butt")
    face = R - 0.62
    s.circle(face, s.linear(-face, face, p["nutFace"][0], 1.0, p["nutFace"][1], 1.0))
    s.ring(face - 0.08, face + 0.05, s.linear(-face, face, WHITE, 0.30, BLACK, 0.30))
    # The bushing, M6 to the nut's 8 mm, in the shadow of the nut's hole
    bush = 3.0
    s.circle(bush + 0.14, BLACK, a=0.55)
    s.circle(bush, s.linear(-bush, bush, p["bush"][0], 1.0, p["bush"][1], 1.0))
    hole = 1.8
    s.ring(hole, hole + 0.28, s.linear(-hole, hole, BLACK, 0.75, WHITE, 0.35))
    s.circle(hole, s.radial(0, 0, hole, "#000000", 1.0, "#141414", 1.0))
    edges(s, p, R)
    s.circle(1.6, s.radial(-1.4, -2.2, 1.6, WHITE, p["spec"] * 0.8, WHITE, 0.0), x=-1.4, y=-2.2)
    return s

# The screw: its own soft contact shadow, since Rack gives a screw none, its pan head, lit at the top, round a flatter
# top, and its Pozidriv recess, a cross with four ticks between its arms, its lower lip lit
def screw(p):
    s = Svg("screw")
    R = 2.2
    s.circle(2.45, s.radial(0, 0.08, 2.45, BLACK, 0.45, BLACK, 0.0, 0.8, 1.0), y=0.08)
    s.circle(R, s.linear(-R, R, p["head"][0], 1.0, p["head"][1], 1.0))
    top = 1.55
    s.circle(top, s.linear(-top, top, p["headTop"][0], 1.0, p["headTop"][1], 1.0))
    s.ring(top - 0.06, top + 0.1, s.linear(-top, top, WHITE, 0.25, BLACK, 0.25))
    s.circle(1.1, s.radial(-0.55, -0.85, 1.1, WHITE, p["spec"], WHITE, 0.0), x=-0.55, y=-0.85)
    w, L = 0.19, 1.15
    cross = [(w, -L), (w, -w), (L, -w), (L, w), (w, w), (w, L), (-w, L), (-w, w), (-L, w), (-L, -w), (-w, -w), (-w, -L)]
    d = 0.36
    diamond = [(0, -d), (d, 0), (0, d), (-d, 0)]
    for pts in (cross, diamond): s.polygon(pts, WHITE, dy=0.09, a=0.5)
    deep = s.linear(-L, L, "#000000", 1.0, "#3C3C3C", 1.0)
    for pts in (cross, diamond): s.polygon(pts, deep)
    for k in range(4):
        t = math.pi / 4 + k * math.pi / 2
        s.line(math.sin(t) * 0.48, -math.cos(t) * 0.48, math.sin(t) * 0.8, -math.cos(t) * 0.8, BLACK, 0.08, 0.65)
    edges(s, p, R, w=0.13, rim=0.15)
    return s

MAKERS = {"knob-bg": knob_bg, "knob": knob, "jack": jack, "screw": screw}

def main():
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "res", "components")
    for kind, make in MAKERS.items():
        for name, p in PALETTES.items():
            path = os.path.normpath(os.path.join(folder, f"{kind}-{name}.svg"))
            with open(path, "w") as fh: fh.write(make(p).text())
            print(path)

main()
