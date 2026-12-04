"""Bottom tray for the COOKED control box (the team's control-box-v16-wire22 release: 250 x 186 x 60 mm,
2 mm walls, 6 mm corners, 80 x 25 mm cable opening centred in the back wall).

The box has no floor. This tray goes under it: the box walls sit on the tray's flat rim, and a low lip
inside the walls keeps it from sliding. The lip leaves a gap under the cable opening so USB, the 5 V brick
lead and the strand cable can lie flat. Uno and breadboards stick to the tray with double-sided tape or Velcro.

Prints flat as-is (lip up), no supports.  Run:  python BuildFiles/make_control_box_base.py
"""
import math, os, struct
from make_control_panel import rrect, wall_with_gap, prism, check_closed, ccw

BOX_W, BOX_D, BOX_R, BOX_WALL = 250.0, 186.0, 6.0, 2.0   # from hardware/control-box/control_box.py
CABLE_W = 80.0                                           # cable opening width in the box's back wall
PLATE_T = 3.0            # tray thickness
CLEAR = 0.4              # gap between the lip and the inside of the box wall, per side
LIP_T, LIP_H = 1.6, 6.0  # lip thickness and height above the plate
GAP = CABLE_W / 2 + 2.0  # lip is left open for x in [-GAP, GAP] along the back (+y) edge

def shells():
    plate = prism(ccw(rrect(BOX_W, BOX_D, BOX_R)), [], 0.0, PLATE_T)
    lw, ld = BOX_W - 2 * (BOX_WALL + CLEAR), BOX_D - 2 * (BOX_WALL + CLEAR)
    lr = BOX_R - BOX_WALL - CLEAR
    lip = prism(ccw(wall_with_gap(lw, ld, lr, LIP_T, -GAP, GAP)), [], PLATE_T - 0.01, PLATE_T + LIP_H)
    return [("plate", plate), ("lip", lip)]

def write_stl(path, parts):
    tris = [t for _, ts in parts for t in ts]
    with open(path, "wb") as f:
        f.write(b"COOKED control box bottom tray".ljust(80, b" "))
        f.write(struct.pack("<I", len(tris)))
        for p in tris:
            ux, uy, uz = (p[1][i] - p[0][i] for i in range(3))
            vx, vy, vz = (p[2][i] - p[0][i] for i in range(3))
            n = (uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx)
            l = math.sqrt(sum(c * c for c in n)) or 1.0
            f.write(struct.pack("<12fH", *(c / l for c in n), *p[0], *p[1], *p[2], 0))
    return len(tris)

if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "3D print - control box bottom")
    os.makedirs(out, exist_ok=True)
    parts = shells()
    for name, ts in parts: check_closed(ts, name)
    n = write_stl(os.path.join(out, "control box bottom tray.stl"), parts)
    print("closed; %d triangles; tray %.0f x %.0f x %.1f mm" % (n, BOX_W, BOX_D, PLATE_T + LIP_H))
