"""Assemble the COOKED control console in its operating orientation, in millimetres.

Keep control_box.py beside this file. Run with CadQuery 2.6.1:
  python control_assembly.py --output control_box_assembled.step
To reuse a housing STEP that matches the parameters in control_box.py:
  python control_assembly.py --shell control_box.step --output control_box_assembled.step

The enclosure is the fabrication solid. Installed controls and under-deck electronics
are reference models for assembly review. The dedicated display breadboard matches the
team's dimensions and occupied columns. The tallest white lead reaches the team's
measured 22 mm above the board. Its route, the other two example leads, the socket
rows and shallow contacts illustrate fit. The full wiring harness is omitted.
Change the welcome text, displayed
score or under-deck placement here. Edit the common panel dimensions and control
centres in control_box.py, then re-export the assembly.
The proposed paint changes only STEP face colours, never fabrication geometry.
"""
from __future__ import annotations

import argparse
from pathlib import Path

import cadquery as cq
import control_box as enclosure

PANEL_Z = enclosure.HEIGHT
DISPLAY_BOARD_Z = PANEL_Z - enclosure.DISPLAY_BOARD_DROP
DIGIT_FACE_Z = DISPLAY_BOARD_Z + enclosure.DIGIT_FACE_HEIGHT
LENS_DEPTH = 0.035
PITCH = enclosure.BREADBOARD_PITCH
SCORE_PITCH = enclosure.SCORE_PITCH
PIN_ROW_Y = (-3.5 * PITCH, 2.5 * PITCH)
LCD_BOARD = (80.0, enclosure.LCD_BOARD_DEPTH, enclosure.LCD_BOARD_THICKNESS)
LCD_BEZEL = (71.36, 24.36, 7.0)

# Conservative table-layout examples. Footprints for both breadboards came from
# the team; heights and the Uno/shield stack are representative for fit review.
LARGE_BB = (-19.0, -35.0)
SMALL_BB = (84.0, 41.0)
UNO = (-17.0, 50.0)
COLORS = {
    'cream':'f4e5c8', 'tomato':'b54c3a', 'ink':'28534d', 'black':'252a28',
    'plastic':'38403b', 'graphite':'172b29', 'chip':'242724', 'green':'386250',
    'mask':'283733', 'lcd':'b3c898', 'lcd_ink':'293e30', 'yellow':'f4bd32',
    'led':'f55c46', 'led_off':'392a29', 'silver':'b4b8ad', 'gold':'b89956',
    'ivory':'ebe8db', 'uno':'237574', 'shield':'335479', 'header':'292c29',
}

def color(name):
    h = COLORS.get(name, name).lstrip('#')
    return cq.Color(*(int(h[i:i+2],16)/255 for i in (0,2,4)))

def box(w,d,h,x=0,y=0,z=0):
    """A centred footprint whose bottom is z."""
    return cq.Solid.makeBox(w,d,h,cq.Vector(x-w/2,y-d/2,z))

def cylinder(radius,height,x=0,y=0,z=0):
    return cq.Solid.makeCylinder(radius,height,cq.Vector(x,y,z))

def rounded_box(width,depth,height,radius,z=0):
    return cq.Workplane('XY').box(width,depth,height,centered=(True,True,False)).edges('|Z').fillet(radius).val().translate((0,0,z))

def polygon(points,height,z=0):
    return cq.Workplane('XY').polyline(points).close().extrude(height).val().translate((0,0,z))

def add(a,name,shape,finish):
    a.add(shape,name=name,color=color(finish))

def locate(a,name,sub,x,y,z=0):
    a.add(sub,name=name,loc=cq.Location(cq.Vector(x,y,z)))

def hole_pattern(s,w,d,r,z0,z1):
    for dx in (-w/2,w/2):
        for dy in (-d/2,d/2):
            s=s.cut(cylinder(r,z1-z0,dx,dy,z0))
    return s

def lcd_display(name,lines):
    """The measured bezel passes through the cutout; the board rests on its underside ring."""
    a=cq.Assembly(name=name)
    board_top=PANEL_Z-enclosure.PANEL-enclosure.LCD_RING_DROP
    bezel_top=board_top+LCD_BEZEL[2]
    pcb=hole_pattern(box(*LCD_BOARD,z=board_top-LCD_BOARD[2]),*enclosure.LCD_PILOT_PITCH,
                     1.55,board_top-LCD_BOARD[2]-.4,board_top+.1)
    add(a,'LCD1602_PCB',pcb,'green')
    # A nominal 64 x 15.6 active area leaves an actual dark frame around the glass.
    ring=box(*LCD_BEZEL,z=board_top).cut(box(64,15.6,1.0,z=bezel_top-.5))
    add(a,'Dark_bezel',ring,'mask')
    add(a,'LCD_glass',box(64,15.6,.48,z=bezel_top-.5),'lcd')
    add(a,'V16_welcome_text',lcd_text(lines,bezel_top-.02),'lcd_ink')
    # Approximate PCF8574 add-on PCB, contrast trimmer, IC and four-pin connector.
    add(a,'Backpack_PCB',box(40,18,1.6,-3,0,board_top-5),'graphite')
    add(a,'I2C_expander',box(10,6,2.2,-3,-1.5,board_top-7.2),'chip')
    add(a,'Contrast_trimmer',box(7,7,4,-16,-1,board_top-9),'shield')
    add(a,'I2C_header',box(10.2,3,4.0,10,5,board_top-9),'header')
    return a

# Five-by-seven dot rows. Complete alphabet for the two game pages shown; the
# lowercase letters match the firmware. Runs of adjacent pixels become a thin bar.
GLYPHS = {
    'A':(14,17,17,31,17,17,17),'B':(30,17,17,30,17,17,30),
    'C':(15,16,16,16,16,16,15),'E':(31,16,16,30,16,16,31),
    'F':(31,16,16,30,16,16,16),'G':(15,16,16,19,17,17,15),
    'I':(14,4,4,4,4,4,14),'K':(17,18,20,24,20,18,17),
    'M':(17,27,21,21,17,17,17),'N':(17,25,21,19,17,17,17),
    'O':(14,17,17,17,17,17,14),'T':(31,4,4,4,4,4,4),
    'a':(0,0,14,1,15,17,15),'c':(0,0,15,16,16,16,15),
    'e':(0,0,14,17,31,16,15),'o':(0,0,14,17,17,17,14),
    'p':(0,0,30,17,30,16,16),'r':(0,0,22,25,16,16,16),
    's':(0,0,15,16,14,1,30),'t':(8,8,30,8,8,9,6),
    '0':(14,17,19,21,25,17,14),'+':(0,4,4,31,4,4,0),
    ':':(0,4,4,0,4,4,0),' ':(0,0,0,0,0,0,0),
}

def lcd_text(lines,z):
    bars=[]
    pitch=.58
    for line_number,line in enumerate(lines):
        if len(line)>16:
            raise ValueError('LCD text must fit 16 columns')
        top=6.1-line_number*7.45
        for char_number,char in enumerate(line):
            left=-29.7+char_number*3.8
            for row,bits in enumerate(GLYPHS[char]):
                column=0
                while column<5:
                    if bits & (16>>column):
                        start=column
                        while column<5 and bits & (16>>column):column+=1
                        bars.append(box((column-start)*pitch-.07,pitch-.07,.018,
                                        left+(start+column)*pitch/2,top-row*pitch,z))
                    else:column+=1
    return cq.Compound.makeCompound(bars)

SEGMENTS={'0':'abcdef','3':'abcdg',' ':'', '1':'bc','2':'abdeg','4':'bcfg',
          '5':'acdfg','6':'acdefg','7':'abc','8':'abcdefg','9':'abcdfg'}

def segment_bar(length,width,vertical,x,y,z):
    # Sharply tapered ends on each strip reproduce the familiar seven-segment outline.
    h=width/2;L=length/2
    p=[(-L,0),(-L+h,-h),(L-h,-h),(L,0),(L-h,h),(-L+h,h)]
    if vertical:p=[(-v,u) for u,v in p]
    return polygon([(x+u,y+v) for u,v in p],LENS_DEPTH,z)

def digits_appearance(centres,text,dot_position):
    active=[];idle=[];z=DIGIT_FACE_Z-LENS_DEPTH
    for i,(x,char) in enumerate(zip(centres,text)):
        seg=SEGMENTS[char]
        positions=[('a',5.7,False,0,6.55),('b',5.75,True,3.15,3.3),
                   ('c',5.75,True,3.15,-3.3),('d',5.7,False,0,-6.55),
                   ('e',5.75,True,-3.15,-3.3),('f',5.75,True,-3.15,3.3),
                   ('g',5.7,False,0,0)]
        for letter,length,vertical,dx,dy in positions:
            (active if letter in seg else idle).append(segment_bar(length,1.02,vertical,x+dx,dy,z))
        (active if i==dot_position else idle).append(cylinder(.47,LENS_DEPTH,x+4.23,-6.53,z))
    return cq.Compound.makeCompound(active),cq.Compound.makeCompound(idle)

def contacts(count, centre_x=0):
    """Short geometric references for leads seated in the board's socket wells."""
    return cq.Compound.makeCompound([
        box(.46,.46,1,centre_x+(i-(count-1)/2)*PITCH,y,DISPLAY_BOARD_Z-1)
        for i in range(count) for y in PIN_ROW_Y
    ])

def clock_display():
    a=cq.Assembly(name='Time_5461AS')
    lit,unlit=digits_appearance([-18.825,-6.275,6.275,18.825],' 300',1)
    body=box(*enclosure.CLOCK_BODY,enclosure.DIGIT_FACE_HEIGHT,z=DISPLAY_BOARD_Z)
    add(a,'Clock_body_four_digits',body.cut(lit,unlit),'black')
    add(a,'Clock_3m00s_lit_segments',lit,'led');add(a,'Unlit_segments',unlit,'led_off')
    add(a,'Pins_columns_01_to_06',contacts(6),'silver')
    return a

def score_display():
    a=cq.Assembly(name='Score_5161AS')
    lit,unlit=digits_appearance([-SCORE_PITCH,0,SCORE_PITCH],'  0',None)
    for i,first_column in enumerate((15,20,25)):
        x=(i-1)*SCORE_PITCH
        body=box(*enclosure.SCORE_BODY,enclosure.DIGIT_FACE_HEIGHT,x,0,DISPLAY_BOARD_Z)
        add(a,'Digit_'+str(i+1),body.cut(lit,unlit),'black')
        add(a,f'Pins_columns_{first_column}_to_{first_column+4}',contacts(5,x),'silver')
    add(a,'Score_0_lit_segments',lit,'led');add(a,'Unlit_segments',unlit,'led_off')
    return a

def column_x(column):
    """Breadboard-local X of terminal columns 1 to 30, relative to board centre."""
    return (column-15.5)*PITCH

def display_breadboard():
    """Measured outside dimensions; socket and rail details are representative."""
    a=cq.Assembly(name='Display_breadboard')
    width, depth, thickness=enclosure.DISPLAY_BOARD_SIZE
    pocket=1.4
    holes=[enclosure.rect(0,0,width-4,2.35)]
    for col in range(1,31):
        for side in (-1,1):
            for row in range(5):
                holes.append(enclosure.rect(column_x(col),side*(1.5+row)*PITCH,1.15,1.15))
    # The battery rails have five groups of five sockets on each side.
    for group in range(5):
        for index in range(5):
            x=(group*6+index-14)*PITCH
            for y in (-22.86,-20.32,20.32,22.86):
                holes.append(enclosure.rect(x,y,1.15,1.15))
    outline=enclosure.rounded_rectangle(width,depth,1.3)
    upper=cq.Solid.extrudeLinear(outline,holes,cq.Vector(0,0,pocket))
    upper=upper.translate((0,0,DISPLAY_BOARD_Z-pocket))
    lower=rounded_box(width,depth,thickness-pocket,1.3,z=DISPLAY_BOARD_Z-thickness)
    plastic=lower.fuse(upper).clean()
    housing=cq.Assembly(plastic,name='Board_moulding_with_socket_wells',color=color('ivory'))
    for face in plastic.Faces():
        b=face.BoundingBox()
        if abs(b.zmin-(DISPLAY_BOARD_Z-pocket))<1e-5 and abs(b.zmax-b.zmin)<1e-5:
            housing._subshape_colors[face]=color('plastic')
    a.add(housing)
    for name,ys,finish in [('Positive_rail_marks',(-24.7,18.55),'tomato'),
                           ('Negative_rail_marks',(-18.55,24.7),'shield')]:
        strips=[box(width-16,.36,.015,0,y,DISPLAY_BOARD_Z) for y in ys]
        add(a,name,cq.Compound.makeCompound(strips),finish)
    return a

def lead_examples():
    """Three cropped routes, one at the measured maximum outside wire height."""
    leads=[]
    sy=5.5*PITCH
    insulation_radius=.47
    for column,outside_height in ((3,10.97),(20,enclosure.MEASURED_MAX_WIRE_HEIGHT),(25,11.67)):
        crest=outside_height-insulation_radius
        x=column_x(column)
        def point(y,z):
            return cq.Vector(x,y,DISPLAY_BOARD_Z+z)
        first=cq.Edge.makeBezier([point(sy,-.65),point(sy,3.6),point(sy+1.8,crest),point(sy+5.4,crest)])
        second=cq.Edge.makeBezier([point(sy+5.4,crest),point(sy+10.5,crest),
                                   point(29.6,3.4),point(29.6,-5.2)])
        spine=cq.Wire.assembleEdges([first,second])
        section=cq.Wire.makeCircle(insulation_radius,point(sy,-.65),cq.Vector(0,0,1))
        leads.append(cq.Solid.sweep(section,[],spine,True))
    return cq.Compound.makeCompound(leads)

def display_assembly():
    assembly=cq.Assembly(name='Populated_display_breadboard')
    assembly.add(display_breadboard(),name='Board')
    cx,cy=enclosure.DISPLAY_BOARD_CENTER
    locate(assembly,'Clock',clock_display(),enclosure.CLOCK[0]-cx,enclosure.CLOCK[1]-cy)
    locate(assembly,'Score',score_display(),enclosure.SCORE[0]-cx,enclosure.SCORE[1]-cy)
    add(assembly,'White_leads_three_clearance_examples',lead_examples(),'ivory')
    return assembly

def joystick():
    a=cq.Assembly(name='Parallax_27800')
    board_top=PANEL_Z-enclosure.PANEL-enclosure.STICK_BOSS_DROP
    board=hole_pattern(box(27.9,35.6,1.6,z=board_top-1.6),*enclosure.STICK_PILOT_PITCH,
                       1.55,board_top-1.7,board_top+.1)
    add(a,'Joystick_PCB',board,'green')
    add(a,'Gimbal_housing_reference',rounded_box(19.7,19.7,9.2,2,board_top),'ivory')
    add(a,'Joystick_header_reference',box(15,3,4,0,-12,board_top-5.6),'header')
    add(a,'Stick_shaft',cylinder(2.85,10.4,z=board_top+9.2),'silver')
    # Neutral-position cup, with a raised outer lip and a depressed centre.
    section=[(0,19.6),(3.8,19.6),(4.6,21.3),(6.4,23.0),(9.4,24.4),
             (12.5,26.4),(13.0,27.5),(13.0,31.9),(12.4,32.8),(11.4,33.0),
             (9.7,32.6),(7.1,31.8),(4.3,31.2),(0,31.0)]
    knob=cq.Workplane('XZ').polyline(section).close().revolve(360,(0,0),(0,1)).val()
    add(a,'Cup_knob_reference',knob.translate((0,0,board_top)),'black')
    return a

def act_button():
    a=cq.Assembly(name='Adafruit_1444')
    # Published 18x18 square bezel, 5 mm exposed plunger, 16 mm mounting bore.
    add(a,'Square_bezel',rounded_box(18.06,18,1.3,3,PANEL_Z),'black')
    add(a,'Yellow_plunger',cq.Workplane('XY').circle(6.5).extrude(5).edges('>Z').fillet(.5).val().translate((0,0,PANEL_Z+1.3)),'yellow')
    add(a,'Mounting_shank',cylinder(7.78,13.9,z=PANEL_Z-13.9),'black')
    nut=cq.Workplane('XY').polygon(6,20.5).circle(7.79).extrude(3.5).val().translate((0,0,PANEL_Z-enclosure.PANEL-3.5))
    add(a,'Retaining_nut',nut,'plastic')
    add(a,'Terminal_housing',rounded_box(13.9,12.0,5.3,1,PANEL_Z-19.2),'black')
    contacts=[box(.55,2.0,3.9,x,y,PANEL_Z-23.1) for x,y in ((-4.7,0),(4.7,0),(0,-3),(0,3))]
    add(a,'Four_contacts_reference',cq.Compound.makeCompound(contacts),'silver')
    return a

def breadboard(name,width,depth,small=False):
    a=cq.Assembly(name=name)
    add(a,'Breadboard_body',rounded_box(width,depth,8.5,1.5),'ivory')
    # A shallow face marking depicts the centre channel. The nominal body is an
    # envelope, not a model of hundreds of internal spring contacts.
    add(a,'Centre_channel_mark',box(width-8,1.1,.015,z=8.5),'plastic')
    if small:
        add(a,'74HC595_reference',box(18.8,6.4,3.3,z=8.52),'chip')
    return a

def controller_stack():
    a=cq.Assembly(name='Uno_and_protoshield_reference')
    board=rounded_box(53.4,68.6,1.6,2,4)
    add(a,'Uno_R3_PCB_envelope',board,'uno')
    add(a,'USB_B_shell_envelope',box(12,16,11,-13.0,32.2,5.6),'silver')
    headers=[box(2.6,43,9.6,x,-2,5.6) for x in (-22.7,22.7)]
    add(a,'Uno_header_rows',cq.Compound.makeCompound(headers),'header')
    add(a,'Prototype_shield_PCB_envelope',rounded_box(53.0,63.0,1.6,2,17),'shield')
    headers=[box(2.6,43,8.4,x,-2,18.6) for x in (-22.7,22.7)]
    add(a,'Shield_header_rows',cq.Compound.makeCompound(headers),'header')
    return a

def build_assembly(shell_path=None,internals=True):
    shell=(cq.importers.importStep(str(shell_path)).val() if shell_path is not None
           else enclosure.build_enclosure())
    if len(shell.Solids())!=1:
        raise ValueError('Expected one united fabrication enclosure.')
    # Use the single real solid so paint is attached to existing faces. Applying
    # colours to the planar engraving floors adds no material to the pockets.
    shell=shell.Solids()[0]
    a=cq.Assembly(name='COOKED_control_console')
    housing=cq.Assembly(shell,name='Printed_housing',color=color('cream'))
    ink={};height=PANEL_Z-enclosure.ENGRAVING_DEPTH
    for face in shell.Faces():
        bounds=face.BoundingBox()
        if abs(bounds.zmin-height)<1e-5 and abs(bounds.zmax-height)<1e-5:
            y=face.Center().y
            # The top sign and outside ticket frame feature tomato red accent paint.
            ink[face]=color('tomato' if y>65 else 'ink')
    # Every key was obtained directly from this solid. The public per-face setter
    # repeats the same ancestor-map build across ~4,000 faces for each paint dot.
    housing._subshape_colors.update(ink)
    a.add(housing)
    locate(a,'Order_LCD',lcd_display('Order_display',('COOKING GAME','ACT to start')),*enclosure.ORDER)
    locate(a,'Kitchen_LCD',lcd_display('Kitchen_display',('Best: 0','Face + press ACT')),*enclosure.KITCHEN)
    locate(a,'Populated_display_breadboard',display_assembly(),*enclosure.DISPLAY_BOARD_CENTER)
    locate(a,'Joystick',joystick(),*enclosure.JOYSTICK)
    locate(a,'ACT',act_button(),*enclosure.SERVE)
    if internals:
        floor=cq.Assembly(name='Loose_electronics_fit_envelopes')
        locate(floor,'Full_breadboard',breadboard('Breadboard_165x56p54',165,56.54),*LARGE_BB)
        locate(floor,'Mini_breadboard_and_595',breadboard('Breadboard_45x34p5',45,34.5,True),*SMALL_BB)
        locate(floor,'Uno_and_shield',controller_stack(),*UNO)
        a.add(floor)
    if len(ink)==0:
        raise ValueError(f'The supplied housing has no engraving floors at z={height:g}.')
    return a

def main():
    parser=argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--shell',type=Path,help='Reuse a STEP made with the same control_box.py parameters.')
    parser.add_argument('--output',type=Path,default=Path('control_box_assembled.step'))
    parser.add_argument('--without-internals',action='store_true')
    args=parser.parse_args()
    model=build_assembly(args.shell,not args.without_internals)
    model.export(str(args.output))
    print(f'Saved {args.output.name}, {len(model.objects)} assembly nodes')

if __name__=='__main__':
    main()
