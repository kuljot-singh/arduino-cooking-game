"""COOKED diner control enclosure. All lengths are millimetres.

Use Python with CadQuery 2.6 or later. Running this script writes a STEP solid
in its operating orientation and a face-down STL in the directory passed on the
command line (the current directory by default). Import build_enclosure() to
place the enclosure in another assembly. The XY origin is the panel centre,
+Y points back toward the board, and the feet rest on Z=0.

The team's recessed-display make_control_panel.py supplies the layout, artwork
and mounts. Both numeric windows run through the full panel thickness so the
displays are visible. The walls, mounts and panel form one fabrication solid.
"""
from math import sqrt
from pathlib import Path

import cadquery as cq


# Enclosure
WIDTH, DEPTH, HEIGHT = 250.0, 186.0, 60.0
WALL, PANEL, CORNER_RADIUS = 2.0, 3.0, 6.0
CABLE_OPENING_WIDTH, CABLE_OPENING_HEIGHT = 80.0, 25.0
ENGRAVING_DEPTH = 1.0

# Module centres, measured from the panel centre
ORDER, KITCHEN = (-62.0, 47.0), (35.0, 8.0)
CLOCK = (40.0, 58.0)
JOYSTICK, SERVE = (-80.0, -45.0), (90.0, -45.0)

# LCD PCB rests against the rings. Screw pilot holes are blind.
LCD_WINDOW, LCD_RING = (71.8, 24.8), (78.0, 34.8)
LCD_RING_DROP, LCD_PILOT_DIAMETER = 4.0, 2.5
LCD_PILOT_PITCH = (74.0, 30.8)
LCD_BOARD_DEPTH, LCD_BOARD_THICKNESS = 35.85, 1.6

# Shared display breadboard. Distances measured from the panel's top surface.
CLOCK_BODY, SCORE_BODY = (50.55, 19.2), (12.55, 19.2)
BREADBOARD_PITCH = 2.54
SCORE = (CLOCK[0] + 18.5 * BREADBOARD_PITCH, CLOCK[1])
SCORE_PITCH = 5 * BREADBOARD_PITCH
DISPLAY_BOARD_SIZE = (82.0, 55.0, 8.5)
DISPLAY_BOARD_CENTER = (CLOCK[0] + 12 * BREADBOARD_PITCH, CLOCK[1])
MEASURED_MAX_WIRE_HEIGHT, WIRE_CLEARANCE = 22.0, 2.0
DISPLAY_BOARD_DROP = PANEL + MEASURED_MAX_WIRE_HEIGHT + WIRE_CLEARANCE
DIGIT_FACE_HEIGHT = 6.84
DISPLAY_POST_DIAMETER, DISPLAY_POST_INSET = 6.0, 3.5
FRONT_POST_ANCHOR_X, FRONT_POST_SLOPE_HEIGHT = (24.0, 110.3), 12.0
VIEW_FRONT, VIEW_BACK = 20.4, 2.0
SHIFT_LABEL = (CLOCK[0] + 19.0, CLOCK[1] + 18.0)
TIPS_LABEL = (SCORE[0] + 7.01, SCORE[1] + 18.0)

# Joystick standoffs and panel button
STICK_DIAMETER, BUTTON_DIAMETER = 25.0, 16.2
STICK_PILOT_PITCH = (15.24, 30.48)
STICK_BOSS_DIAMETER, STICK_PILOT_DIAMETER, STICK_BOSS_DROP = 7.0, 2.6, 10.0

# Original 5 x 7 letterforms, ticket and pixel art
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


def rectangle_points(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def polygon(points):
    """A planar closed wire from XY points at Z=0."""
    return cq.Wire.makePolygon([cq.Vector(x, y, 0) for x, y in points], close=True)


def rect(cx, cy, w, h):
    return polygon(rectangle_points(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2))


def circle(cx, cy, diameter):
    return cq.Wire.makeCircle(diameter / 2, cq.Vector(cx, cy, 0), cq.Vector(0, 0, 1))


def rounded_rectangle(w, h, r):
    """Four tangent circular arcs and four straight edges."""
    x, y, mid = w / 2, h / 2, r / sqrt(2)
    return (cq.Workplane("XY").moveTo(-x + r, -y).lineTo(x - r, -y)
            .threePointArc((x - r + mid, -y + r - mid), (x, -y + r))
            .lineTo(x, y - r)
            .threePointArc((x - r + mid, y - r + mid), (x - r, y))
            .lineTo(-x + r, y)
            .threePointArc((-x + r - mid, y - r + mid), (-x, y - r))
            .lineTo(-x, -y + r)
            .threePointArc((-x + r - mid, -y + r - mid), (-x + r, -y))
            .close().val())


def pixel_art(rows, cx, cy, pitch=1.2, dot=1.0):
    left = cx - max(map(len, rows)) * pitch / 2
    top = cy + len(rows) * pitch / 2
    shapes = []
    for y, row in enumerate(rows):
        for x, mark in enumerate(row):
            if mark == "#":
                px = left + (x + 0.5) * pitch
                py = top - (y + 0.5) * pitch
                shapes.append(rectangle_points(px-dot/2, py-dot/2, px+dot/2, py+dot/2))
    return shapes


def artwork_polygons():
    """Engraved polygons in panel coordinates, before extrusion."""
    def label(word, x, y, pitch=1.2, dot=1.0):
        rows = [" ".join(FONT[ch][row] for ch in word) for row in range(7)]
        return pixel_art(rows, x, y, pitch, dot)

    def dashes(x0, y0, x1, y1, sides="tlrb"):
        dash, gap, width = 2.4, 1.2, 1.0
        marks = []
        for side in sides:
            horiz = side in "tb"
            a, b = (x0 + 1.5, x1 - 1.5) if horiz else (y0 + 1.5, y1 - 1.5)
            fixed = {"t": y1, "b": y0, "l": x0, "r": x1}[side]
            count = max(1, int((b - a + gap) // (dash + gap)))
            start = a + (b - a - count*dash - (count-1)*gap)/2
            for i in range(count):
                s = start + i*(dash+gap)
                if horiz:
                    marks.append(rectangle_points(s, fixed-width/2, s+dash, fixed+width/2))
                else:
                    marks.append(rectangle_points(fixed-width/2, s, fixed+width/2, s+dash))
        return marks

    marks = []
    for word, x, y in [
        ("ORDER UP!", ORDER[0], ORDER[1] - 27), ("SHIFT", *SHIFT_LABEL),
        ("TIPS", *TIPS_LABEL), ("KITCHEN", KITCHEN[0], KITCHEN[1] - 26),
        ("SERVE", SERVE[0], SERVE[1] - 19), ("MOVE", JOYSTICK[0], JOYSTICK[1] - 25),
    ]:
        marks.extend(label(word, x, y))

    sy = DEPTH / 2 - 10.5
    marks.extend(label("COOKED", 0, sy, 1.8, 1.5))
    marks.extend(dashes(-40, sy - 8.5, 40, sy + 7.3))

    x, y = ORDER
    marks.append(rectangle_points(x - 42, y + 23, x + 42, y + 24.2))
    marks.extend(dashes(x - 40, y - 16, x + 40, y + 16, "tlr"))
    for clip_x in (x - 30, x + 30):
        marks.append(rectangle_points(clip_x - .5, y + 17.4, clip_x + .5, y + 22.2))

    tooth, span = 3.2, 80.0
    teeth = int(span // tooth)
    start = x - 40 + (span - teeth * tooth) / 2
    for i in range(teeth):
        left = start + i * tooth
        marks.append([(left + tooth / 2, y - 17.8),
                      (left + tooth - .4, y - 16), (left + .4, y - 16)])

    marks.extend(pixel_art(BELL, SERVE[0] - 22, SERVE[1]))
    marks.extend(pixel_art(BURGER, 5.0, -45.0))
    return marks


def extrusion(outline, holes, bottom, top):
    return cq.Solid.extrudeLinear(outline, holes, cq.Vector(0, 0, top-bottom)).translate((0, 0, bottom))


def offsets(cx, cy, spacing):
    for sign_x in (-1, 1):
        for sign_y in (-1, 1):
            yield cx + sign_x * spacing[0]/2, cy + sign_y * spacing[1]/2


def lcd_clip(x, y, side, underside):
    """8 mm wide finger with three graduated insertion steps under the PCB."""
    edge = LCD_BOARD_DEPTH / 2
    board_top = underside - LCD_RING_DROP
    hook = board_top - LCD_BOARD_THICKNESS - 0.15
    # Section coordinates are outward from the PCB centre, and absolute Z.
    profile = [(edge+.2, underside), (edge+1.4, underside), (edge+1.4, hook-1.35),
               (edge, hook-1.35), (edge, hook-1.10), (edge-.2, hook-1.10),
               (edge-.2, hook-.8), (edge-.4, hook-.8), (edge-.4, hook),
               (edge+.2, hook)]
    wire = cq.Wire.makePolygon([cq.Vector(x-4, y+side*d, z) for d, z in profile], close=True)
    return cq.Solid.extrudeLinear(wire, [], cq.Vector(8, 0, 0))


def display_window_bounds():
    """Recessed clock and score apertures in XY, in (xmin, ymin, xmax, ymax) order."""
    y0 = CLOCK[1] - CLOCK_BODY[1] / 2 - VIEW_FRONT
    y1 = CLOCK[1] + CLOCK_BODY[1] / 2 + VIEW_BACK
    return [(CLOCK[0] - CLOCK_BODY[0] / 4 + 0.5, y0, CLOCK[0] + CLOCK_BODY[0] / 2 - 0.3, y1),
            (SCORE[0] - 3 * SCORE_BODY[0] / 2 - 0.3, y0, SCORE[0] + 3 * SCORE_BODY[0] / 2 + 0.3, y1)]


def build_enclosure(with_walls=True):
    """Return the joined control-box solid, with the face up and the table at Z=0."""
    if not (0 < ENGRAVING_DEPTH < PANEL < DISPLAY_BOARD_DROP < HEIGHT):
        raise ValueError("Require engraving depth < panel thickness < display board depth < box height.")
    if not (WIDTH > CABLE_OPENING_WIDTH and CABLE_OPENING_HEIGHT < HEIGHT-PANEL):
        raise ValueError("Cable opening must fit below the panel within the back wall.")

    underside = HEIGHT - PANEL
    outline = rounded_rectangle(WIDTH, DEPTH, CORNER_RADIUS)
    inside = rounded_rectangle(WIDTH-2*WALL, DEPTH-2*WALL, CORNER_RADIUS-WALL)
    details = []
    if with_walls:
        walls = extrusion(outline, [inside], 0, underside)
        opening = cq.Solid.makeBox(CABLE_OPENING_WIDTH, WALL+2, CABLE_OPENING_HEIGHT+1,
                                   cq.Vector(-CABLE_OPENING_WIDTH/2, DEPTH/2-WALL-1, -1))
        details.append(walls.cut(opening))

    through = [rect(*ORDER, *LCD_WINDOW), rect(*KITCHEN, *LCD_WINDOW),
               circle(*JOYSTICK, STICK_DIAMETER), circle(*SERVE, BUTTON_DIAMETER)]
    through.extend(polygon(rectangle_points(*bounds)) for bounds in display_window_bounds())

    # Both the engraving layer and its backing have the same through apertures.
    back = extrusion(outline, through, underside, HEIGHT-ENGRAVING_DEPTH)
    designs = [polygon(points) for points in artwork_polygons()]
    face = extrusion(outline, through+designs, HEIGHT-ENGRAVING_DEPTH, HEIGHT)

    for x, y in (ORDER, KITCHEN):
        pilots = [circle(px, py, LCD_PILOT_DIAMETER) for px, py in offsets(x, y, LCD_PILOT_PITCH)]
        details.append(extrusion(rect(x, y, *LCD_RING), [rect(x, y, *LCD_WINDOW)]+pilots,
                                 underside-LCD_RING_DROP, underside))
        details.extend(lcd_clip(x, y, side, underside) for side in (-1, 1))

    board_top = HEIGHT - DISPLAY_BOARD_DROP
    post_spacing = (DISPLAY_BOARD_SIZE[0] - 2 * DISPLAY_POST_INSET,
                    DISPLAY_BOARD_SIZE[1] - 2 * DISPLAY_POST_INSET)
    for x, y in offsets(*DISPLAY_BOARD_CENTER, post_spacing):
        if y > DISPLAY_BOARD_CENTER[1]:
            details.append(extrusion(circle(x, y, DISPLAY_POST_DIAMETER), [], board_top, underside))
        else:
            # The enlarged apertures span the front two board contact pads. Anchor
            # their columns beside the windows and shift back to the same pads low
            # in the cavity. This leaves both sightlines clear and prints face down.
            anchor = FRONT_POST_ANCHOR_X[0 if x < DISPLAY_BOARD_CENTER[0] else 1]
            sweep = cq.Vector(anchor - x, 0, FRONT_POST_SLOPE_HEIGHT)
            contact = cq.Solid.extrudeLinear(circle(x, y, DISPLAY_POST_DIAMETER), [], sweep)
            details.append(contact.translate((0, 0, board_top)))
            details.append(extrusion(circle(anchor, y, DISPLAY_POST_DIAMETER), [],
                                     board_top+FRONT_POST_SLOPE_HEIGHT, underside))
    for x, y in offsets(*JOYSTICK, STICK_PILOT_PITCH):
        details.append(extrusion(circle(x,y,STICK_BOSS_DIAMETER), [circle(x,y,STICK_PILOT_DIAMETER)],
                                 underside-STICK_BOSS_DROP, underside))

    # Fuse the simple lower features first so thousands of engraving edges do
    # not enter intermediate Boolean operations.
    backing = back.fuse(*details).clean()
    merged = backing.fuse(face).clean()
    solids = merged.Solids()
    if len(solids) != 1 or not solids[0].isValid():
        raise RuntimeError("The enclosure did not produce one valid solid.")
    return solids[0]


def export_enclosure(directory, panel_only=False):
    directory = Path(directory)
    directory.mkdir(exist_ok=True, parents=True)
    enclosure = build_enclosure(with_walls=not panel_only)
    name = 'control_panel' if panel_only else 'control_box'
    cq.exporters.export(enclosure, str(directory/f'{name}.step'))
    for_print = enclosure.rotate((0,0,0),(1,0,0),180).translate((0,0,HEIGHT))
    cq.exporters.export(for_print, str(directory/f'{name}_print.stl'),
                        tolerance=0.045, angularTolerance=0.14)
    return enclosure


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', nargs='?', default='.')
    parser.add_argument('--panel-only', action='store_true', help='Export the face and its mounts without the case walls.')
    args = parser.parse_args()
    export_enclosure(args.directory, panel_only=args.panel_only)
