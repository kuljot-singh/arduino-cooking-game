# COOKED player control box for the team's V16 game.
# Run python make_control_panel.py to write the face-down housing and panel-only
# meshes, plus an actual-size panel layout SVG, beside this script.
#
# All sizes in mm, from the team's measurements:
#   score digit 5161AS block 12.55 x 19.2, lit digit 7.5 x 14.12; clock 5461AS block 50.55 x 19.2
#   LCD1602 board 80 x 35.85, screen 71.36 x 24.36, corner holes ~73.3-75 x 30.5-31
#   Parallax joystick board 27.9 x 35.6, holes 15.24 x 30.48 (datasheet); ACT = Adafruit 1444 (16 mm hole)
# The outer panel top is z=H. Four posts hold the working display breadboard
# face-up below two through-windows. The front posts angle around the apertures.
# The LCD mounting rings and clips hold the two LCD boards.

import math, os, struct

H, T = 60.0, 3.0            # overall height (panel top to wall bottom), panel thickness
RIM = 1.2                    # layer split for triangulating the engraved face
SKIN = 1.0                   # depth of the engraved dot-matrix labels (deep enough to hold paint)
WALL = 2.0
OW, OD = 250.0, 186.0        # outside size (fits the X1 Carbon's 256 x 256 bed)
CORNER = 6.0                 # outside corner radius (inside: CORNER - WALL)
NOTCH = (-40.0, 40.0, 25.0)  # cable opening in the back wall: x from, x to, height from the bottom

def R(v): return round(v, 4)
def rect(cx, cy, w, h):      # counter-clockwise
    return [(cx - w / 2, cy - h / 2), (cx + w / 2, cy - h / 2), (cx + w / 2, cy + h / 2), (cx - w / 2, cy + h / 2)]
def rectxy(x0, y0, x1, y1): return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
def circle(cx, cy, r, n=None):
    n = n or max(24, int(2 * math.pi * r / 0.5))
    return [(cx + r * math.cos(2 * math.pi * i / n), cy + r * math.sin(2 * math.pi * i / n)) for i in range(n)]
def arc(cx, cy, r, a0, a1, n=10):            # degrees, a0 -> a1 inclusive
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
def rrect(w, h, r):                           # rounded rectangle centred on 0,0, counter-clockwise
    X, Y = w / 2, h / 2
    return (arc(X - r, -Y + r, r, -90, 0) + arc(X - r, Y - r, r, 0, 90) +
            arc(-X + r, Y - r, r, 90, 180) + arc(-X + r, -Y + r, r, 180, 270))
def wall_with_gap(w, h, r, t, gx0, gx1):
    """Rounded wall ring with a gap in the back (+y) edge between x = gx0 and gx1 (one simple polygon)."""
    X, Y, Xi, Yi, ri = w / 2, h / 2, w / 2 - t, h / 2 - t, r - t
    outer = ([(gx0, Y), (-X + r, Y)] + arc(-X + r, Y - r, r, 90, 180)[1:] + arc(-X + r, -Y + r, r, 180, 270) +
             arc(X - r, -Y + r, r, 270, 360) + arc(X - r, Y - r, r, 0, 90) + [(gx1, Y)])
    inner = ([(gx1, Yi), (Xi - ri, Yi)] + arc(Xi - ri, Yi - ri, ri, 90, 0)[1:] + arc(Xi - ri, -Yi + ri, ri, 0, -90) +
             arc(-Xi + ri, -Yi + ri, ri, -90, -180) + arc(-Xi + ri, Yi - ri, ri, 180, 90) + [(gx0, Yi)])
    return outer + inner
def area(ring): return sum(ring[i][0] * ring[(i + 1) % len(ring)][1] - ring[(i + 1) % len(ring)][0] * ring[i][1] for i in range(len(ring))) / 2
def ccw(ring): return ring if area(ring) > 0 else ring[::-1]
def cw(ring): return ring[::-1] if area(ring) > 0 else ring

# ---------------------------------------------------------------- layout (top view, y = toward the back)
ORDER = (-62.0, 47.0)        # order LCD centre
KITCH = (35.0, 8.0)          # kitchen LCD centre
CLOCK = (40.0, 58.0)         # clock body centre
# The clock and score digits sit on their own half-size breadboard (82 x 55 x 8.5): clock legs in columns
# 1-6, score digits in 15-19 / 20-24 / 25-29. Column 1 is 4.17 mm in from the board's end, pitch 2.54.
PITCH_BB = 2.54
SCORE = (CLOCK[0] + 18.5 * PITCH_BB, CLOCK[1])        # middle score digit: 46.99 mm right of the clock
DBOARD = (82.0, 55.0)                                  # display breadboard
DBOARD_C = (CLOCK[0] + 12.0 * PITCH_BB, CLOCK[1])      # its centre: clock centre is 30.48 mm left of it
FACE_H = 6.84                # display face above the breadboard surface (measured)
POST = T + 22.0 + 2.0        # panel thickness + measured wire loop + clearance
RECESS = POST - FACE_H       # display face below the panel top (20.16 mm with the confirmed parts)
VIEW = 20.4                   # windows open this much extra toward the player so the recessed digits read well
JOY = (-80.0, -45.0)
ACT = (90.0, -45.0)
LCD_WIN = (71.8, 24.8)       # screen 71.36 x 24.36 + 0.44
LCD_RING = (78.0, 34.8)      # ring the LCD board rests on (inside the 80 x 35.85 board)
LCD_PILOT = [(sx * 37.0, sy * 15.4) for sx in (-1, 1) for sy in (-1, 1)]
JOY_HOLE_R = 12.5
JOY_BOSS = [(sx * 7.62, sy * 15.24) for sx in (-1, 1) for sy in (-1, 1)]
ACT_R = 8.1

# ---------------------------------------------------------------- dot-matrix labels (5 x 7)
FONT = {
 'O': [" ### ", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "],
 'R': ["#### ", "#   #", "#   #", "#### ", "# #  ", "#  # ", "#   #"],
 'D': ["#### ", "#   #", "#   #", "#   #", "#   #", "#   #", "#### "],
 'E': ["#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#####"],
 'U': ["#   #", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "],
 'P': ["#### ", "#   #", "#   #", "#### ", "#    ", "#    ", "#    "],
 '!': ["  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "     ", "  #  "],
 'S': [" ####", "#    ", "#    ", " ### ", "    #", "    #", "#### "],
 'H': ["#   #", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"],
 'I': ["#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "#####"],
 'F': ["#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#    "],
 'T': ["#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  "],
 'K': ["#   #", "#  # ", "# #  ", "##   ", "# #  ", "#  # ", "#   #"],
 'C': [" ####", "#    ", "#    ", "#    ", "#    ", "#    ", " ####"],
 'N': ["#   #", "##  #", "# # #", "#  ##", "#   #", "#   #", "#   #"],
 'V': ["#   #", "#   #", "#   #", "#   #", "#   #", " # # ", "  #  "],
 'M': ["#   #", "## ##", "# # #", "#   #", "#   #", "#   #", "#   #"],
 ' ': ["     "] * 7,
}
BELL = ["    #    ", "   ###   ", "  #####  ", "  #####  ", "  #####  ", " ####### ", "#########", "         ", "    #    "]
BURGER = ["  #######  ", " ######### ", "###########", "           ", "# # # # # #", "###########",
          "           ", "###########", " ######### "]
PITCH, DOT = 1.2, 1.0
LABELS = [("ORDER UP!", -62.0, 20.0), ("SHIFT", CLOCK[0] + 19.0, 76.0), ("TIPS", SCORE[0] + 7.01, 76.0),
          ("KITCHEN", 35.0, -18.0), ("SERVE", 90.0, -64.0), ("MOVE", -80.0, -70.0)]
SIGN = ("COOKED", 0.0, 82.5, 1.8, 1.5)       # the big diner sign across the back edge: text, x, y, pitch, dot
RAIL = rectxy(-104.0, 70.0, -20.0, 71.2)     # the "ticket rail" line above the order LCD

def grid_dots(rows, cx, cy, pitch=PITCH, dot=DOT):
    """Dot-matrix picture: rows of '#' / ' ', centred on cx, cy."""
    w = max(len(r) for r in rows)
    x0, y0 = cx - w * pitch / 2, cy + len(rows) * pitch / 2
    return [rect(x0 + c * pitch + pitch / 2, y0 - r * pitch - pitch / 2, dot, dot)
            for r, row in enumerate(rows) for c, px in enumerate(row) if px == '#']

def label_dots(text, cx, cy, pitch=PITCH, dot=DOT):
    rows = [" ".join(FONT[ch][r] for ch in text) for r in range(7)]
    return grid_dots(rows, cx, cy, pitch, dot)

def dashed_rect(x0, y0, x1, y1, dash=2.4, gap=1.2, w=1.0, sides="tlrb"):
    """Engraved dashed outline: separate dashes so each is its own small hole."""
    out = []
    def run(a, b, fixed, horiz):
        n = max(1, int((b - a + gap) // (dash + gap)))
        start = a + ((b - a) - (n * dash + (n - 1) * gap)) / 2
        for i in range(n):
            s = start + i * (dash + gap)
            out.append(rectxy(s, fixed - w / 2, s + dash, fixed + w / 2) if horiz else rectxy(fixed - w / 2, s, fixed + w / 2, s + dash))
    if 't' in sides: run(x0 + 1.5, x1 - 1.5, y1, True)
    if 'b' in sides: run(x0 + 1.5, x1 - 1.5, y0, True)
    if 'l' in sides: run(y0 + 1.5, y1 - 1.5, x0, False)
    if 'r' in sides: run(y0 + 1.5, y1 - 1.5, x1, False)
    return out

def torn_edge(x0, x1, y, tooth=3.2, depth=1.8):
    """Row of small triangles pointing down: the torn bottom of the order ticket."""
    n = int((x1 - x0) // tooth)
    s = x0 + ((x1 - x0) - n * tooth) / 2
    return [[(s + i * tooth + 0.4, y), (s + (i + 1) * tooth - 0.4, y), (s + (i + 0.5) * tooth, y - depth)][::-1] for i in range(n)]

def engraving():
    """Every engraved mark on the front face (each a separate small hole, none touching)."""
    out = [d for text, x, y in LABELS for d in label_dots(text, x, y)]
    t, x, y, p, dot = SIGN
    out += label_dots(t, x, y, p, dot)
    out += dashed_rect(-40.0, 74.0, 40.0, 89.8)                       # sign frame
    out += [RAIL]
    out += dashed_rect(-102.0, 31.0, -22.0, 63.0, sides="tlr")        # order ticket, torn bottom edge
    out += torn_edge(-102.0, -22.0, 31.0)
    out += [rectxy(-92.5, 64.4, -91.5, 69.2), rectxy(-32.5, 64.4, -31.5, 69.2)]   # ticket clips to the rail
    out += grid_dots(BELL, 68.0, -45.0)                               # bell next to SERVE
    out += grid_dots(BURGER, 5.0, -45.0)                              # burger in the middle
    return out

# ---------------------------------------------------------------- extrusion of a polygon with holes
def yat(e, x):
    (ax, ay), (bx, by) = sorted(e)
    if x == ax: return ay
    if x == bx: return by
    return R(ay + (by - ay) * (x - ax) / (bx - ax))

def prism(outer, holes, z0, z1):
    """Closed triangle shell: outer ring (ccw) minus holes (cw), from z0 to z1. Holes must not touch."""
    rings = [ccw([(R(x), R(y)) for x, y in outer])] + [cw([(R(x), R(y)) for x, y in h]) for h in holes]
    edges = [(r[i], r[(i + 1) % len(r)]) for r in rings for i in range(len(r)) if r[i] != r[(i + 1) % len(r)]]
    xs = sorted({p[0] for r in rings for p in r})
    vx = {}
    for r in rings:
        for x, y in r: vx.setdefault(x, set()).add(y)
    z0, z1 = R(z0), R(z1)
    tris = []
    for i in range(len(xs) - 1):
        x0, x1 = xs[i], xs[i + 1]
        xm = (x0 + x1) / 2
        cross = [e for e in edges if e[0][0] != e[1][0] and min(e[0][0], e[1][0]) <= x0 and max(e[0][0], e[1][0]) >= x1]
        def ym(e):
            (ax, ay), (bx, by) = sorted(e)
            return ay + (by - ay) * (xm - ax) / (bx - ax)
        cross.sort(key=ym)
        assert len(cross) % 2 == 0, "odd crossing count"
        for k in range(0, len(cross), 2):
            lo, hi = cross[k], cross[k + 1]
            ya0, ya1, yb0, yb1 = yat(lo, x0), yat(lo, x1), yat(hi, x0), yat(hi, x1)
            right = sorted(y for y in vx.get(x1, ()) if ya1 < y < yb1)
            left = sorted((y for y in vx.get(x0, ()) if ya0 < y < yb0), reverse=True)
            poly = [(x0, ya0), (x1, ya1)] + [(x1, y) for y in right] + [(x1, yb1), (x0, yb0)] + [(x0, y) for y in left]
            pts = []
            for p in poly:
                if not pts or pts[-1] != p: pts.append(p)
            if pts[0] == pts[-1]: pts.pop()
            if len(pts) < 3: continue
            cx = sum(p[0] for p in pts) / len(pts); cy = sum(p[1] for p in pts) / len(pts)
            for j in range(len(pts)):
                a, b = pts[j], pts[(j + 1) % len(pts)]
                tris.append(((cx, cy, z1), (a[0], a[1], z1), (b[0], b[1], z1)))
                tris.append(((cx, cy, z0), (b[0], b[1], z0), (a[0], a[1], z0)))
    for a, b in edges:                      # side walls, split where the top/bottom faces have vertices
        if a[0] == b[0]:
            lo, hi = min(a[1], b[1]), max(a[1], b[1])
            ys = sorted({a[1], b[1]} | {y for y in vx[a[0]] if lo < y < hi})
            if a[1] > b[1]: ys.reverse()
            pts = [(a[0], y) for y in ys]
        else:
            lo, hi = min(a[0], b[0]), max(a[0], b[0])
            mid = [x for x in xs if lo < x < hi]
            if a[0] > b[0]: mid.reverse()
            pts = [a] + [(x, yat((a, b), x)) for x in mid] + [b]
        for p, q in zip(pts, pts[1:]):      # inside is on the left of every edge (outer ccw, holes cw)
            tris.append(((p[0], p[1], z0), (q[0], q[1], z0), (q[0], q[1], z1)))
            tris.append(((p[0], p[1], z0), (q[0], q[1], z1), (p[0], p[1], z1)))
    return tris

def check_closed(tris, name):
    d = {}
    for t in tris:
        for i in range(3):
            a, b = t[i], t[(i + 1) % 3]
            d[(a, b)] = d.get((a, b), 0) + 1
    bad = sum(1 for (a, b), n in d.items() if d.get((b, a), 0) != n)
    assert bad == 0, "%s: %d unmatched edges" % (name, bad)

# ---------------------------------------------------------------- build the shells
def through_holes():
    return [rect(*ORDER, *LCD_WIN), rect(*KITCH, *LCD_WIN), circle(*JOY, JOY_HOLE_R), circle(*ACT, ACT_R)]
def windows():
    """Recessed display windows: full display height plus VIEW mm toward the player (-y), 2 mm toward the back.
    Clock: from the 2nd digit's left edge to the body's right edge (hides the unused far-left digit)."""
    y0, y1 = CLOCK[1] - 9.6 - VIEW, CLOCK[1] + 9.6 + 2.0
    return [rectxy(CLOCK[0] - 50.55 / 4 + 0.5, y0, CLOCK[0] + 50.55 / 2 - 0.3, y1),
            rectxy(SCORE[0] - 3 * 12.55 / 2 - 0.3, y0, SCORE[0] + 3 * 12.55 / 2 + 0.3, y1)]

def panel_shells(z_top):
    outline = rrect(OW, OD, CORNER)
    dots = engraving()
    zb = z_top - T
    return [("panel bottom", prism(outline, through_holes() + windows(), zb, z_top - RIM + 0.01)),
            ("panel middle", prism(outline, through_holes() + windows(), z_top - RIM, z_top - SKIN + 0.01)),
            ("panel skin", prism(outline, through_holes() + windows() + dots, z_top - SKIN, z_top))]

def under_shells(z_under):
    s = []
    for name, c in (("order LCD ring", ORDER), ("kitchen LCD ring", KITCH)):
        holes = [rect(*c, *LCD_WIN)] + [circle(c[0] + dx, c[1] + dy, 1.25, 20) for dx, dy in LCD_PILOT]
        s.append((name, prism(rect(*c, *LCD_RING), holes, z_under - 4.0, z_under + 0.02)))
        # Snap clips on both long edges of the LCD board (80 x 35.85, ~1.6 thick). The board top rests
        # on the ring at z_under - 4; each finger's hook catches under the board, with stepped lead-ins.
        pcb_top, pcb_t, edge = z_under - 4.0, 1.6, 35.85 / 2
        for sy in (-1, 1):
            def band(a, b): return (c[1] + sy * a, c[1] + sy * b) if sy > 0 else (c[1] + sy * b, c[1] + sy * a)
            fy0, fy1 = band(edge + 0.2, edge + 1.4)                       # 1.2 mm finger, 0.2 mm off the board edge
            s.append((name + " clip", prism(rectxy(c[0] - 4, fy0, c[0] + 4, fy1), [], pcb_top - pcb_t - 1.5, z_under + 0.02)))
            hook_top = pcb_top - pcb_t - 0.15
            for k, (reach, z0, z1) in enumerate(((0.6, hook_top - 0.8, hook_top),
                                                 (0.4, hook_top - 1.1, hook_top - 0.8 + 0.01),
                                                 (0.2, hook_top - 1.35, hook_top - 1.1 + 0.01))):
                hy0, hy1 = band(edge + 0.2 - reach, edge + 0.25)
                s.append((name + " hook %d" % k, prism(rectxy(c[0] - 4, hy0, c[0] + 4, hy1), [], z0, z1)))
    # Display breadboard: 4 posts hold its top surface POST mm under the panel (hot glue / tape it on).
    for k, (sx, sy) in enumerate(((-1, -1), (1, -1), (-1, 1), (1, 1))):
        px, py = DBOARD_C[0] + sx * (DBOARD[0] / 2 - 3.5), DBOARD_C[1] + sy * (DBOARD[1] / 2 - 3.5)
        board_z = z_under - (POST - T)
        radius = 3.0
        if sy > 0:
            s.append(("rear display post %d" % k, prism(circle(px, py, radius, 36), [], board_z, z_under + 0.02)))
        else:
            # Start beside the viewing opening. The sloping end meets the original board pad.
            anchor = 24.0 if sx < 0 else 110.3
            rise = 12.0
            joint_z = board_z + rise
            upper = prism(circle(anchor, py, radius, 36), [], joint_z - 0.01, z_under + 0.02)
            lower = prism(circle(px, py, radius, 36), [], board_z, joint_z)
            shift = anchor - px
            lower = [tuple((R(x + shift * (z - board_z) / rise), y, z) for x, y, z in tri) for tri in lower]
            s.extend([("front display anchor %d" % k, upper), ("sloping display post %d" % k, lower)])
    for k, (dx, dy) in enumerate(JOY_BOSS):
        s.append(("joystick boss %d" % k, prism(circle(JOY[0] + dx, JOY[1] + dy, 3.5, 40), [circle(JOY[0] + dx, JOY[1] + dy, 1.3, 20)],
                                            z_under - 10.0, z_under + 0.02)))
    return s

def wall_shells():
    zt = H - T + 0.02
    nx0, nx1, nh = NOTCH
    inner = rrect(OW - 2 * WALL, OD - 2 * WALL, CORNER - WALL)
    return [("walls below the cable opening", prism(wall_with_gap(OW, OD, CORNER, WALL, nx0, nx1), [], 0, nh + 0.02)),
            ("walls above the cable opening", prism(rrect(OW, OD, CORNER), [inner], nh, zt))]

def write_stl(path, shells, flip_height):
    """Binary STL, turned face-down for printing (180 deg about x: y -> -y, z -> height - z)."""
    tris = [t for _, ts in shells for t in ts]
    with open(path, "wb") as f:
        f.write(b"Overcooked diner control panel".ljust(80, b" "))
        f.write(struct.pack("<I", len(tris)))
        for t in tris:
            p = [(x, -y, flip_height - z) for x, y, z in t]
            ux, uy, uz = (p[1][i] - p[0][i] for i in range(3))
            vx_, vy, vz = (p[2][i] - p[0][i] for i in range(3))
            n = (uy * vz - uz * vy, uz * vx_ - ux * vz, ux * vy - uy * vx_)
            l = math.sqrt(sum(c * c for c in n)) or 1.0
            f.write(struct.pack("<12fH", *(c / l for c in n), *p[0], *p[1], *p[2], 0))
    return len(tris)

def write_svg(path):
    W, D = OW, OD
    def pts(ring): return " ".join("%.2f,%.2f" % (x + W / 2, D / 2 - y) for x, y in ring)
    s = ['<svg xmlns="http://www.w3.org/2000/svg" width="%gmm" height="%gmm" viewBox="0 0 %g %g">' % (W, D, W, D),
         '<polygon points="%s" fill="#d9b67c" stroke="#7a5a2a" stroke-width="0.4"/>' % pts(rrect(W, D, CORNER))]
    s.append('<polygon points="%s" fill="none" stroke="#7a5a2a" stroke-width="0.3" stroke-dasharray="1.5 1"/>' % pts(rect(*DBOARD_C, *DBOARD)))
    for c in (ORDER, KITCH): s.append('<polygon points="%s" fill="none" stroke="#7a5a2a" stroke-width="0.3" stroke-dasharray="1.5 1"/>' % pts(rect(*c, 80, 35.85)))
    s.append('<polygon points="%s" fill="none" stroke="#7a5a2a" stroke-width="0.3" stroke-dasharray="1.5 1"/>' % pts(rect(*JOY, 27.9, 35.6)))
    for r in through_holes() + windows(): s.append('<polygon points="%s" fill="#1c1c1c"/>' % pts(r))
    for d in engraving(): s.append('<polygon points="%s" fill="#5a3f1a"/>' % pts(d))
    for dx, dy in JOY_BOSS: s.append('<circle cx="%.2f" cy="%.2f" r="3.5" fill="none" stroke="#7a5a2a" stroke-width="0.3"/>' % (JOY[0] + dx + W / 2, D / 2 - JOY[1] - dy))
    s.append('<rect x="%g" y="0" width="%g" height="1.2" fill="#c0392b"/>' % (NOTCH[0] + W / 2, NOTCH[1] - NOTCH[0]))
    s.append('</svg>')
    open(path, "w").write("\n".join(s))

if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "3D print - control panel")
    os.makedirs(out, exist_ok=True)
    full = panel_shells(H) + under_shells(H - T) + wall_shells()
    for name, ts in full: check_closed(ts, name)
    n1 = write_stl(os.path.join(out, "control box - diner (print face down).stl"), full, H)
    only = panel_shells(T) + under_shells(0.0)
    for name, ts in only: check_closed(ts, name)
    n2 = write_stl(os.path.join(out, "control panel only - diner (print face down).stl"), only, T)
    write_svg(os.path.join(out, "control panel layout.svg"))
    print("all %d shells closed; box %d triangles, panel-only %d triangles" % (len(full), n1, n2))
