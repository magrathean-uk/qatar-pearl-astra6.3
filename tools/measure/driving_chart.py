"""The Pearl driving chart. Plan view of the same vector data loaded by the app."""

import html
import pathlib

from read_ways import ways

starts = pathlib.Path(__file__).resolve().parents[2] / "assets" / "spawns.txt"
starts = [
    line.split(" ", 3)
    for line in starts.read_text().splitlines()
    if line and not line.startswith("#")
]
sc = 0.239
ink = "#16353d"
white = "#fffcf2"
aqua = "#a9d6d1"
highlight = "#9c3248"
amber = "#ebc794"
out = [
    '<svg xmlns="http://www.w3.org/2000/svg" width="2080" height="1170" viewBox="0 0 2080 1170"><defs><linearGradient id="g" x1="0" y1="0" x2="0.68" y2="1"><stop stop-color="#a3cfcc"/><stop offset="1" stop-color="#669fa8"/></linearGradient><clipPath id="water"><rect width="1510" height="1170"/></clipPath></defs><rect width="2080" height="1170" fill="#123840"/><g clip-path="url(#water)"><rect width="1510" height="1170" fill="url(#g)"/>'
]


def at(x, z):
    return 633 + x * sc, 558 + z * sc


def txt(
    x, y, s, size, col=ink, font="Avenir Next", w=500, space=0, anchor="start", extra=""
):
    out.append(
        f'<text x="{x:.1f}" y="{y:.1f}" font-family="{font}" font-size="{size}" fill="{col}" font-weight="{w}" letter-spacing="{space}" text-anchor="{anchor}" {extra}>{html.escape(str(s))}</text>'
    )


def line(x, y, u, v, col, w=1):
    out.append(f'<path d="M{x} {y} L{u} {v}" stroke="{col}" stroke-width="{w}"/>')


def points(p):
    return " ".join("{:.2f},{:.2f}".format(*at(x, z)) for x, z in p)


def poly(p, c, sw=0, stroke="none"):
    out.append(
        f'<polygon points="{points(p)}" fill="{c}" stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round"/>'
    )


def path(p, c, sw):
    out.append(
        f'<polyline points="{points(p)}" fill="none" stroke="{c}" stroke-width="{sw:.2f}" stroke-linejoin="round" stroke-linecap="round"/>'
    )


for stroke, col in [(39, "#8cbfbd"), (18, "#a7d1c7"), (5, "#d1e5ce"), (0.7, "#928d72")]:
    for k, i, p, t, x, z in ways:
        if k == "land":
            poly(p, "#ece7d8", stroke, col)
for kind in ["beach", "area", "water", "building", "path", "roadedge", "road"]:
    for k, i, p, t, x, z in ways:
        if k != kind and not (kind == "roadedge" and k == "road"):
            continue
        if k == "beach":
            poly(p, "#ecd5a8")
        if k == "water":
            poly(p, "#79b7ba")
        if k == "area" and set(t.values()) & {
            "park",
            "pitch",
            "garden",
            "recreation_ground",
            "grass",
            "wood",
            "flowerbed",
        }:
            poly(p, "#a9bf94")
        if k == "building":
            poly(
                p,
                "#ad9987" if float(t.get("pearl:height", "0")) > 55 else "#c5b2a0",
                0.45,
                "#a59485",
            )
        if k == "path":
            path(p, "#fff9ea", 0.65)
        if k == "road":
            wd = max(0.86, sc * float(t["pearl:width"]))
            big = t["highway"] in (
                "trunk",
                "trunk_link",
                "primary",
                "secondary",
                "secondary_link",
                "primary_link",
            )
            if kind == "roadedge":
                path(p, "#958d7a" if big else "#bbb3a3", wd + (1.65 if big else 0.94))
            else:
                path(p, "#fbf5e4" if not big else "#efb77e", wd)
for x, z, s in [(-591, 1550, "A R A B I A N   G U L F")]:
    a, b = at(x, z)
    txt(a, b, s, 14, "#2b5b63", w=600, space=2, anchor="middle")


def label(ax, az, lx, lz, name, anchor):
    u, v = at(ax, az)
    x, y = at(lx, lz)
    ln = "#37676a"
    fit = 1 if anchor == "end" else -1
    line(u, v, x + fit * 18, y - 5, ln, 1.8)
    line(x + fit * 18, y - 5, x + fit * 8, y - 5, ln, 1.8)
    out.append(
        f'<circle cx="{u}" cy="{v}" r="4.4" fill="{ln}" stroke="#fcf6df" stroke-width="1.6"/>'
    )
    txt(x, y, name, 17, ink, w=600, space=1.75, anchor=anchor)


label(-1350, -904, -1210, -1620, "GEWAN ISLAND", "start")
label(2871, 603, 2370, 300, "ISOLA DANA   /   I", "end")
label(-602, 75, -1045, 1010, "MARSA ARABIA   /   J", "end")
label(-37, -710, 625, -1580, "MARSA MALAZ", "start")
for key, (x, z, yaw, name) in enumerate(starts, 1):
    a, b = at(float(x), float(z))
    col = highlight if key == 1 else ink
    out.append(
        f'<g transform="translate({a:.2f} {b:.2f})"><g transform="rotate({yaw})"><path d="M-10 -16 L0 -32 L10 -16 Z" fill="{col}" stroke="{white}" stroke-width="2" stroke-linejoin="round"/></g><circle r="18" fill="{col}" stroke="{white}" stroke-width="3"/></g>'
    )
    txt(a, b + 7, key % 10, 21, white, w=700, anchor="middle")
out.append("</g>")
# North and metric scale
out.append(
    '<g transform="translate(1433 87)"><path d="M0 -23 L-10 15 L0 8 L10 15 Z" fill="#13383d"/><path d="M0 -23 V8 L10 15 Z" fill="#fffcf2"/></g>'
)
txt(1433, 53, "N", 15, w=700, anchor="middle")
x = 1170
y = 1033
line(x, y, x + 500 * sc, y, ink, 3)
for v in (0, 250, 500):
    u = x + v * sc
    line(u, y - 6, u, y + 4, ink, 2)
    txt(u, y + 22, str(v) + (" m" if v == 500 else ""), 14, anchor="middle")
txt(48, 1134, "Map data © OpenStreetMap contributors   /   ODbL 1.0", 14, ink, w=600)
a = 1567
e = 2025
txt(
    a, 68, "Q A T A R     /     D R I V I N G   G U I D E", 15, amber, w=650, space=1.45
)
txt(a - 3, 160, "The Pearl", 84, white, "Baskerville", 400, -1.75)
txt(a, 208, "Drive a large four-by-four", 26, aqua, w=450)
line(a, 250, e, 250, "#427078", 1.5)
txt(a, 300, "STARTING POINTS", 16, amber, w=650, space=3)
txt(e, 300, "PRESS 1–9 OR 0", 14, aqua, w=500, space=2, anchor="end")
txt(e, 319, "with Shift while driving", 14, aqua, w=450, anchor="end")
for n, row in enumerate(starts, 1):
    y = 307 + 40 * n
    txt(a, y, str(n % 10), 22, amber if n == 1 else aqua, w=650)
    txt(a + 51, y, row[3], 24, white, w=600 if n == 1 else 450)
line(a, 740, e, 740, "#427078", 1.5)
txt(a, 792, "AT THE WHEEL", 16, amber, w=650, space=3)
for n, (k, v) in enumerate(
    [
        ("W or ↑", "Drive forwards"),
        ("A / D", "Steer left / right"),
        ("S or ↓", "Brake, then hold to reverse"),
        ("Space", "Handbrake"),
        ("C / drag", "Switch view / look around"),
        ("P", "Hands-free driving on or off"),
        ("T / I", "Canal tour / Isola Dana"),
        ("J / K", "St Regis arrival / Al Safliya"),
        ("V / G", "Venezia / Porto gateway"),
        ("E / F", "Viva Bahriya / Floresta Gardens"),
        ("Delete", "Back on the nearest lane"),
        ("X", "Hold to look behind"),
        ("L", "Cycle four daylight settings"),
        ("N", "Switch night on or off"),
        ("H / B", "Marine haze / blue sky"),
        ("M", "Mute sound"),
    ]
):
    y = 820 + n * 21
    txt(a, y, k, 20, aqua, w=650)
    txt(a + 154, y, v, 20, white, w=450)
out.append("</svg>")
print("".join(out))
