"""Make the base plate engraving for each keyboard in the unit list.

    pip install ezdxf matplotlib
    python make_engraving.py            # every unit
    python make_engraving.py smith      # one unit
    python make_engraving.py --shared   # one design with no name, to add names later
    python make_engraving.py --plain    # the table only: no thank you, no name

Names come from firmware/units.csv (or units.example.csv if that doesn't exist)
and the table from docs/keymap.csv, so the plate always matches the firmware.
The plate column (6th) sets the name on the plate if it differs from the screen;
"plain" gives the table only, and "none" skips the unit.
For each unit it writes, in out/:

    engraving-<id>.dxf   1:1 in mm. Layer ENGRAVE: closed outlines, filled solid.
                         Layer REFERENCE: plate edge and holes, not engraved.
                         Layer FILL_PREVIEW: the same shapes filled, to show the result.
                         Layer NOTES: dimensions and notes for the shop, outside the plate.
    engraving-<id>.pdf   1:1 drawing with dimensions and notes for the shop.
    engraving-<id>.eps   1:1 artwork for engravers who prefer EPS. Black: engrave.
                         Red: plate edge and holes, not engraved.
    engraving-<id>.png   preview.

Everything is drawn as seen when looking at the underside of the plate.
"""
import csv
import sys
from pathlib import Path

import ezdxf
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.font_manager import FontProperties
from matplotlib.patches import Circle, FancyBboxPatch, PathPatch
from matplotlib.path import Path as MPath
from matplotlib.textpath import TextPath
from matplotlib.transforms import Affine2D

# ---- Settings (mm) ----
PLATE_W, PLATE_H, PLATE_R = 82.0, 67.0, 4.0
HOLE_INSET, HOLE_D, FOOT_D = 4.5, 3.4, 9.0
MARGIN = 3.0            # keep engraving this far from the plate edge
THANKS = "Thank you for everything"
TITLE_CAP = 3.3         # capital letter height of the two big lines
TITLE_W = 58.0          # they shrink to fit this, to stay clear of the feet
TABLE_X, TABLE_W = 3.6, 74.8
TABLE_TOP, TABLE_BOTTOM = 55.6, 11.0
SIDE_W = 9.4            # left strip with the last four bits
RULE = 0.14

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
OUT = HERE / "out"

MONO = FontProperties(fname=str(Path(matplotlib.get_data_path()) / "fonts/ttf/DejaVuSansMono-Bold.ttf"))
SANS = FontProperties(fname=str(Path(matplotlib.get_data_path()) / "fonts/ttf/DejaVuSans.ttf"))
CAP = 0.729             # capital height of DejaVu as a fraction of the font size

SHORT = {
    "Backspace": "Bksp", "Delete": "Del", "Print Screen": "PrtSc", "Caps Lock": "Caps",
    "Insert": "Ins", "Page Up": "PgUp", "Page Down": "PgDn",
    "Left Ctrl": "LCtrl", "Left Shift": "LShift", "Left Alt": "LAlt", "Left Win/Cmd": "LWin",
    "Right Ctrl": "RCtrl", "Right Shift": "RShift", "Right Alt": "RAlt", "Right Win/Cmd": "RWin",
}


def label(key):
    if key.startswith("Ctrl+"):
        return "^" + key[5:]
    return SHORT.get(key, key)


def text(s, x, y, cap, font, max_w=None, rotate=0):
    """Text centred on x, with the middle of its capitals at y."""
    p = TextPath((0, 0), s, size=cap / CAP, prop=font, usetex=False)
    b = p.get_extents()
    scale = min(1.0, max_w / b.width) if max_w else 1.0
    # labels are only narrowed; big lines shrink in both directions
    sy = scale if cap >= 2.5 else 1.0
    t = (Affine2D().translate(-(b.x0 + b.x1) / 2, -cap / 2).scale(scale, sy)
         .rotate_deg(rotate).translate(x, y))
    return p.transformed(t)


def bar(x0, y0, x1, y1):
    return MPath([(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)], closed=True)


def artwork(owner, keys, thanks=True):
    paths = []
    if thanks:
        paths.append(text(THANKS, PLATE_W / 2, 60.2, TITLE_CAP, SANS, TITLE_W))
    if owner:
        paths.append(text(owner, PLATE_W / 2, 6.3, TITLE_CAP, SANS, TITLE_W))
    cols = [h for h in range(16) if any(keys[h * 16 + i] for i in range(16))]
    cw = (TABLE_W - SIDE_W) / len(cols)
    head = 5.6                                  # caption line + column bits
    rh = (TABLE_TOP - TABLE_BOTTOM - head) / 16
    x0, x1 = TABLE_X + SIDE_W, TABLE_X + TABLE_W
    y0 = TABLE_TOP - head

    paths.append(text("first four bits", (x0 + x1) / 2, TABLE_TOP - 1.0, 1.2, SANS))
    paths.append(text("last four bits", TABLE_X + 0.9, (y0 + TABLE_BOTTOM) / 2, 1.2, SANS, rotate=90))
    for c, h in enumerate(cols):
        paths.append(text(f"{h:04b}", x0 + cw * (c + 0.5), TABLE_TOP - 3.9, 1.35, MONO))
    for low in range(16):
        y = y0 - rh * (low + 0.5)
        paths.append(text(f"{low:04b}", TABLE_X + 5.5, y, 1.35, MONO))
        for c, h in enumerate(cols):
            s = label(keys[h * 16 + low])
            if s:
                big = len(s) == 1
                paths.append(text(s, x0 + cw * (c + 0.5), y, 1.4 if big else 1.2,
                                  MONO if big else SANS, cw - 0.9))
    paths.append(bar(TABLE_X + 2.4, y0 - RULE / 2, x1, y0 + RULE / 2))
    paths.append(bar(x0 - RULE / 2, TABLE_BOTTOM, x0 + RULE / 2, TABLE_TOP - 2.4))
    for low in (4, 8, 12):
        y = y0 - rh * low - 0.12         # clear of the tails on g, j, { above
        paths.append(bar(x0 + RULE, y - 0.04, x1, y + 0.04))
    return paths


def loops(path):
    """Closed outlines as point lists, curves split finely enough to look smooth."""
    fine = path.transformed(Affine2D().scale(100))      # to_polygons flattens to ~1 unit
    for poly in fine.to_polygons(closed_only=True):
        pts = [(float(x) / 100, float(y) / 100) for x, y in poly]
        if pts[0] == pts[-1]:
            pts.pop()
        if len(pts) > 2:
            yield pts


NOTES = [
    "0b-board base plate, laser marking",
    "Scale 1:1, dimensions in mm. Do not mark this text.",
    "Mark ONE side only, after the surface finish.",
    "Drawn as seen looking at the marked side.",
    "Layer ENGRAVE: mark these shapes, filled solid.",
    "Layer FILL_PREVIEW: shows how the filled result should look.",
    "Layer REFERENCE: plate edge and holes, position only, do not mark.",
    "Smallest text is 1.2 mm tall and must be clearly readable.",
]

HOLES = [(x, y) for x in (HOLE_INSET, PLATE_W - HOLE_INSET) for y in (HOLE_INSET, PLATE_H - HOLE_INSET)]


def write_dxf(name, paths):
    doc = ezdxf.new("R2000", setup=True, units=ezdxf.units.MM)
    doc.layers.add("ENGRAVE", color=7)
    doc.layers.add("REFERENCE", color=1)
    doc.layers.add("FILL_PREVIEW", color=8)
    doc.layers.add("NOTES", color=5)
    m = doc.modelspace()
    for p in paths:
        hatch = m.add_hatch(color=ezdxf.const.BYLAYER, dxfattribs={"layer": "FILL_PREVIEW", "hatch_style": 0})
        for pts in loops(p):
            hatch.paths.add_polyline_path(pts, is_closed=True, flags=ezdxf.const.BOUNDARY_PATH_EXTERNAL)
        for pts in loops(p):
            m.add_lwpolyline(pts, close=True, dxfattribs={"layer": "ENGRAVE"})
    w, h, r, k = PLATE_W, PLATE_H, PLATE_R, 0.41421356237      # k: 90 degree arc
    m.add_lwpolyline([(r, 0, 0), (w - r, 0, k), (w, r, 0), (w, h - r, k), (w - r, h, 0),
                      (r, h, k), (0, h - r, 0), (0, r, k)], format="xyb", close=True,
                     dxfattribs={"layer": "REFERENCE"})
    for c in HOLES:
        m.add_circle(c, HOLE_D / 2, dxfattribs={"layer": "REFERENCE"})
    look = {"dimlfac": 1.0, "dimtxt": 2.0, "dimasz": 1.5, "dimexe": 1.0, "dimexo": 0.8, "dimgap": 0.6, "dimdec": 1, "dimzin": 8}
    dims = [((0, -9), (0, 0), (w, 0), 0), ((-9, 0), (0, 0), (0, h), 90),
            ((0, h + 5), (0, h), (HOLE_INSET, h - HOLE_INSET), 0),
            ((w + 6, h), (w, h), (w - HOLE_INSET, h - HOLE_INSET), 90)]
    for base, a, b, angle in dims:
        m.add_linear_dim(base=base, p1=a, p2=b, angle=angle, override=look, dxfattribs={"layer": "NOTES"}).render()
    for i, line in enumerate(NOTES):
        m.add_text(line, height=2.2, dxfattribs={"layer": "NOTES"}).set_placement((w + 18, h - 4 - 4.6 * i))
    m.add_text(f"4 holes {HOLE_D:g} dia, corners R{PLATE_R:g}", height=2.2,
               dxfattribs={"layer": "NOTES"}).set_placement((w + 18, h - 4 - 4.6 * len(NOTES)))
    doc.saveas(OUT / f"{name}.dxf")


def draw(ax, paths, ink, plate, edge):
    ax.add_patch(FancyBboxPatch((PLATE_R, PLATE_R), PLATE_W - 2 * PLATE_R, PLATE_H - 2 * PLATE_R,
                                boxstyle=f"round,pad={PLATE_R}", fc=plate, ec=edge, lw=0.5))
    for p in paths:
        ax.add_patch(PathPatch(p, fc=ink, ec="none", lw=0))


def write_png(name, paths):
    fig = plt.figure(figsize=((PLATE_W + 6) / 25.4, (PLATE_H + 6) / 25.4))
    ax = fig.add_axes([0, 0, 1, 1]); ax.set_xlim(-3, PLATE_W + 3); ax.set_ylim(-3, PLATE_H + 3); ax.axis("off")
    draw(ax, paths, "#d9dbde", "#17181a", "#17181a")
    for c in HOLES:
        ax.add_patch(Circle(c, FOOT_D / 2, fc="#3a3c40", ec="none"))
        ax.add_patch(Circle(c, 2.85, fc="#8d9096", ec="none"))
    fig.savefig(OUT / f"{name}.png", dpi=500, facecolor="#eceff3"); plt.close(fig)


def write_pdf(name, paths):
    W, H = 210, 148                                             # A5 landscape
    fig = plt.figure(figsize=(W / 25.4, H / 25.4))
    ax = fig.add_axes([0, 0, 1, 1]); ox, oy = 28, 50
    ax.set_xlim(-ox, W - ox); ax.set_ylim(-oy, H - oy); ax.axis("off")
    draw(ax, paths, "black", "none", "black")
    for c in HOLES:
        ax.add_patch(Circle(c, HOLE_D / 2, fc="none", ec="black", lw=0.5))

    def dim(a, b, s, off, rot=0):
        ax.annotate("", a, b, arrowprops=dict(arrowstyle="<->", lw=0.5, shrinkA=0, shrinkB=0))
        ax.text((a[0] + b[0]) / 2 + off[0], (a[1] + b[1]) / 2 + off[1], s, fontsize=7, ha="center", va="center", rotation=rot)
    dim((0, -8), (PLATE_W, -8), f"{PLATE_W:g}", (0, -2.6))
    dim((-8, 0), (-8, PLATE_H), f"{PLATE_H:g}", (-2.6, 0), 90)
    dim((TABLE_X, PLATE_H + 5), (TABLE_X + TABLE_W, PLATE_H + 5), f"{TABLE_W:g} (table, centred)", (0, 2.4))
    for x in (0, PLATE_W): ax.plot([x, x], [-1, -9], "k", lw=0.3)
    for y in (0, PLATE_H): ax.plot([-1, -9], [y, y], "k", lw=0.3)
    ax.text(PLATE_W + 10, PLATE_H, "\n".join([
        "0b-board base plate engraving", name, "",
        "Scale 1:1, dimensions in mm.", "Material: 3 mm black anodised", "aluminium or brushed stainless.", "",
        "Mark one side only, after the", "surface finish.", "Drawn as seen from that side.", "",
        "DXF layer ENGRAVE: fill the closed", "outlines solid, so the result looks",
        "exactly like this drawing.", "DXF layer REFERENCE: plate edge and", "holes, for position only. Do not mark.", "",
        f"4 holes, {HOLE_D:g} dia, {HOLE_INSET:g} from both edges.", f"Plate corners R{PLATE_R:g}."]), fontsize=7.5, va="top", linespacing=1.45)
    fig.savefig(OUT / f"{name}.pdf"); plt.close(fig)


def write_eps(name, paths):
    fig = plt.figure(figsize=(PLATE_W / 25.4 + 0.2, PLATE_H / 25.4 + 0.2))
    m = 2.54
    ax = fig.add_axes([0, 0, 1, 1]); ax.set_xlim(-m, PLATE_W + m); ax.set_ylim(-m, PLATE_H + m); ax.axis("off")
    draw(ax, paths, "black", "none", "red")
    for c in HOLES:
        ax.add_patch(Circle(c, HOLE_D / 2, fc="none", ec="red", lw=0.5))
    fig.savefig(OUT / f"{name}.eps"); plt.close(fig)


def main():
    with open(ROOT / "docs/keymap.csv", encoding="utf-8-sig", newline="") as f:
        keys = {int(r["decimal"]): r["key"] for r in csv.DictReader(f)}
    assert sorted(keys) == list(range(256)), "keymap.csv should list 0-255"

    units = ROOT / "firmware/units.csv"
    if not units.exists():
        units = ROOT / "firmware/units.example.csv"
    rows = [line.split(",") for line in units.read_text(encoding="utf-8-sig").splitlines()
            if line.strip() and not line.startswith("#")]
    wanted = sys.argv[1:]
    special = wanted in (["--shared"], ["--plain"])
    if special:
        rows, wanted = [[wanted[0][2:], ""]], []
    missing = set(wanted) - {r[0].strip() for r in rows}
    if missing:
        sys.exit(f"Not in {units.name}: {', '.join(sorted(missing))}")
    OUT.mkdir(exist_ok=True)
    if not special:
        print(f"Names from {units.name}")
    for r in rows:
        uid, owner = r[0].strip(), r[1].strip()
        plate = r[5].strip() if len(r) > 5 else ""
        if (wanted and uid not in wanted) or plate == "none":
            continue
        plain = plate == "plain" or (special and uid == "plain")
        owner = "" if plain else plate or owner
        name = f"engraving-{uid}"
        paths = artwork(owner, keys, thanks=not plain)
        write_dxf(name, paths); write_pdf(name, paths); write_eps(name, paths); write_png(name, paths)
        print(f"  {name}: {owner or ('table only' if plain else 'no name')}")


if __name__ == "__main__":
    main()
